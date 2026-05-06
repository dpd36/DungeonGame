#include "Game/System/SystemLoader/LoadModelAsset.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <numeric>
#include <sstream>
#include <stdexcept>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>

namespace Game
{
    namespace
    {
        constexpr const char* kLogCategory = "LoadModelAsset";

        template <std::size_t N>
        void CopyArray(const std::vector<double>& source,
                       const std::array<float, N>& defaults,
                       std::array<float, N>& destination)
        {
            destination = defaults;
            const std::size_t count = std::min<std::size_t>(N, source.size());
            for (std::size_t index = 0; index < count; ++index)
            {
                destination[index] = static_cast<float>(source[index]);
            }
        }

        const tinygltf::Accessor& GetAccessor(const tinygltf::Model& model,
                                              int accessorIndex,
                                              const char* label)
        {
            if (accessorIndex < 0 || accessorIndex >= static_cast<int>(model.accessors.size()))
            {
                throw std::runtime_error(std::string(label) + " accessor index out of range");
            }

            return model.accessors[accessorIndex];
        }

        const tinygltf::BufferView& GetBufferView(const tinygltf::Model& model,
                                                  const tinygltf::Accessor& accessor,
                                                  const char* label)
        {
            if (accessor.bufferView < 0 || accessor.bufferView >= static_cast<int>(model.bufferViews.size()))
            {
                throw std::runtime_error(std::string(label) + " buffer view index out of range");
            }

            return model.bufferViews[accessor.bufferView];
        }

        const unsigned char* GetAccessorData(const tinygltf::Model& model,
                                             const tinygltf::Accessor& accessor,
                                             const tinygltf::BufferView& bufferView,
                                             const char* label)
        {
            if (bufferView.buffer < 0 || bufferView.buffer >= static_cast<int>(model.buffers.size()))
            {
                throw std::runtime_error(std::string(label) + " buffer index out of range");
            }

            const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];
            const std::size_t offset = bufferView.byteOffset + accessor.byteOffset;

            if (offset >= buffer.data.size())
            {
                throw std::runtime_error(std::string(label) + " byte offset out of range");
            }

            return buffer.data.data() + offset;
        }

        std::size_t GetStride(const tinygltf::Accessor& accessor,
                              const tinygltf::BufferView& bufferView,
                              int componentCount,
                              int componentType,
                              const char* label)
        {
            const int stride = accessor.ByteStride(bufferView);
            if (stride > 0)
            {
                return static_cast<std::size_t>(stride);
            }

            const int componentSize = tinygltf::GetComponentSizeInBytes(componentType);
            if (componentSize <= 0)
            {
                throw std::runtime_error(std::string(label) + " component size is invalid");
            }

            return static_cast<std::size_t>(componentCount * componentSize);
        }

        std::vector<float> ReadFloatAccessor(const tinygltf::Model& model,
                                             int accessorIndex,
                                             int expectedType,
                                             int expectedComponentCount,
                                             const char* label)
        {
            const tinygltf::Accessor& accessor = GetAccessor(model, accessorIndex, label);
            if (accessor.type != expectedType)
            {
                throw std::runtime_error(std::string(label) + " accessor type is unsupported");
            }

            if (accessor.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
            {
                throw std::runtime_error(std::string(label) + " must use FLOAT components");
            }

            const tinygltf::BufferView& bufferView = GetBufferView(model, accessor, label);
            const unsigned char* sourceData = GetAccessorData(model, accessor, bufferView, label);
            const std::size_t stride = GetStride(accessor,
                                                bufferView,
                                                expectedComponentCount,
                                                accessor.componentType,
                                                label);

            std::vector<float> result(accessor.count * static_cast<std::size_t>(expectedComponentCount));
            for (std::size_t elementIndex = 0; elementIndex < accessor.count; ++elementIndex)
            {
                const unsigned char* element = sourceData + (elementIndex * stride);
                std::memcpy(result.data() + (elementIndex * expectedComponentCount),
                            element,
                            sizeof(float) * static_cast<std::size_t>(expectedComponentCount));
            }

            return result;
        }

        std::vector<std::uint32_t> ReadIndexAccessor(const tinygltf::Model& model,
                                                     int accessorIndex)
        {
            const char* label = "indices";
            const tinygltf::Accessor& accessor = GetAccessor(model, accessorIndex, label);
            if (accessor.type != TINYGLTF_TYPE_SCALAR)
            {
                throw std::runtime_error("Index accessor must be SCALAR");
            }

            const tinygltf::BufferView& bufferView = GetBufferView(model, accessor, label);
            const unsigned char* sourceData = GetAccessorData(model, accessor, bufferView, label);
            const std::size_t stride = GetStride(accessor,
                                                bufferView,
                                                1,
                                                accessor.componentType,
                                                label);

            std::vector<std::uint32_t> indices(accessor.count);

            for (std::size_t index = 0; index < accessor.count; ++index)
            {
                const unsigned char* element = sourceData + (index * stride);
                switch (accessor.componentType)
                {
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                    indices[index] = *reinterpret_cast<const std::uint8_t*>(element);
                    break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                    indices[index] = *reinterpret_cast<const std::uint16_t*>(element);
                    break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                    indices[index] = *reinterpret_cast<const std::uint32_t*>(element);
                    break;
                default:
                    throw std::runtime_error("Index accessor component type is unsupported");
                }
            }

            return indices;
        }

        void PopulatePrimitiveVertices(ModelPrimitive& primitive,
                                       const std::vector<float>& positions,
                                       const std::vector<float>* normals,
                                       const std::vector<float>* texcoords,
                                       const std::vector<float>* tangents)
        {
            const std::size_t vertexCount = positions.size() / 3;
            primitive.vertices.resize(vertexCount);

            for (std::size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
            {
                ModelVertex& vertex = primitive.vertices[vertexIndex];
                vertex.position = {
                    positions[(vertexIndex * 3) + 0],
                    positions[(vertexIndex * 3) + 1],
                    positions[(vertexIndex * 3) + 2]
                };

                if (normals)
                {
                    vertex.normal = {
                        (*normals)[(vertexIndex * 3) + 0],
                        (*normals)[(vertexIndex * 3) + 1],
                        (*normals)[(vertexIndex * 3) + 2]
                    };
                }

                if (texcoords)
                {
                    vertex.texcoord0 = {
                        (*texcoords)[(vertexIndex * 2) + 0],
                        (*texcoords)[(vertexIndex * 2) + 1]
                    };
                }

                if (tangents)
                {
                    vertex.tangent = {
                        (*tangents)[(vertexIndex * 4) + 0],
                        (*tangents)[(vertexIndex * 4) + 1],
                        (*tangents)[(vertexIndex * 4) + 2],
                        (*tangents)[(vertexIndex * 4) + 3]
                    };
                }
            }
        }

        ModelPrimitive LoadPrimitive(const tinygltf::Model& model,
                                     const tinygltf::Primitive& gltfPrimitive,
                                     const std::string& primitiveName)
        {
            if (gltfPrimitive.mode != TINYGLTF_MODE_TRIANGLES)
            {
                throw std::runtime_error("Only triangle primitives are supported");
            }

            const auto positionIt = gltfPrimitive.attributes.find("POSITION");
            if (positionIt == gltfPrimitive.attributes.end())
            {
                throw std::runtime_error("Primitive is missing POSITION data");
            }

            ModelPrimitive primitive;
            primitive.name = primitiveName;
            primitive.materialIndex = gltfPrimitive.material;

            const std::vector<float> positions =
                ReadFloatAccessor(model, positionIt->second, TINYGLTF_TYPE_VEC3, 3, "POSITION");

            std::vector<float> normals;
            std::vector<float> texcoords;
            std::vector<float> tangents;

            const auto normalIt = gltfPrimitive.attributes.find("NORMAL");
            if (normalIt != gltfPrimitive.attributes.end())
            {
                normals = ReadFloatAccessor(model, normalIt->second, TINYGLTF_TYPE_VEC3, 3, "NORMAL");
                primitive.hasNormals = true;
            }

            const auto texcoordIt = gltfPrimitive.attributes.find("TEXCOORD_0");
            if (texcoordIt != gltfPrimitive.attributes.end())
            {
                texcoords = ReadFloatAccessor(model, texcoordIt->second, TINYGLTF_TYPE_VEC2, 2, "TEXCOORD_0");
                primitive.hasTexcoord0 = true;
            }

            const auto tangentIt = gltfPrimitive.attributes.find("TANGENT");
            if (tangentIt != gltfPrimitive.attributes.end())
            {
                tangents = ReadFloatAccessor(model, tangentIt->second, TINYGLTF_TYPE_VEC4, 4, "TANGENT");
                primitive.hasTangents = true;
            }

            PopulatePrimitiveVertices(primitive,
                                      positions,
                                      primitive.hasNormals ? &normals : nullptr,
                                      primitive.hasTexcoord0 ? &texcoords : nullptr,
                                      primitive.hasTangents ? &tangents : nullptr);

            if (gltfPrimitive.indices >= 0)
            {
                primitive.indices = ReadIndexAccessor(model, gltfPrimitive.indices);
            }
            else
            {
                primitive.indices.resize(primitive.vertices.size());
                std::iota(primitive.indices.begin(), primitive.indices.end(), 0U);
                Log::Warning(kLogCategory,
                             "Primitive '%s' has no index buffer; generated sequential indices.",
                             primitive.name.c_str());
            }

            return primitive;
        }

        void LoadMeshes(const tinygltf::Model& model, ModelAsset& outModel)
        {
            outModel.meshes.clear();
            outModel.meshes.reserve(model.meshes.size());

            for (std::size_t meshIndex = 0; meshIndex < model.meshes.size(); ++meshIndex)
            {
                const tinygltf::Mesh& gltfMesh = model.meshes[meshIndex];

                ModelMesh mesh;
                mesh.name = gltfMesh.name.empty()
                    ? ("mesh_" + std::to_string(meshIndex))
                    : gltfMesh.name;
                mesh.primitives.reserve(gltfMesh.primitives.size());

                for (std::size_t primitiveIndex = 0; primitiveIndex < gltfMesh.primitives.size(); ++primitiveIndex)
                {
                    const std::string primitiveName =
                        mesh.name + "_primitive_" + std::to_string(primitiveIndex);
                    mesh.primitives.push_back(
                        LoadPrimitive(model, gltfMesh.primitives[primitiveIndex], primitiveName));
                }

                outModel.meshes.push_back(std::move(mesh));
            }
        }

        void LoadMaterials(const tinygltf::Model& model, ModelAsset& outModel)
        {
            outModel.materials.clear();
            outModel.materials.reserve(model.materials.size());

            for (const tinygltf::Material& gltfMaterial : model.materials)
            {
                ModelMaterial material;
                material.name = gltfMaterial.name;
                CopyArray(gltfMaterial.pbrMetallicRoughness.baseColorFactor,
                          std::array<float, 4> { 1.0f, 1.0f, 1.0f, 1.0f },
                          material.baseColorFactor);
                CopyArray(gltfMaterial.emissiveFactor,
                          std::array<float, 3> { 0.0f, 0.0f, 0.0f },
                          material.emissiveFactor);
                material.metallicFactor = static_cast<float>(gltfMaterial.pbrMetallicRoughness.metallicFactor);
                material.roughnessFactor = static_cast<float>(gltfMaterial.pbrMetallicRoughness.roughnessFactor);
                material.alphaMode = gltfMaterial.alphaMode.empty() ? "OPAQUE" : gltfMaterial.alphaMode;
                material.alphaCutoff = static_cast<float>(gltfMaterial.alphaCutoff);
                material.doubleSided = gltfMaterial.doubleSided;
                outModel.materials.push_back(std::move(material));
            }
        }

        void LoadNodes(const tinygltf::Model& model, ModelAsset& outModel)
        {
            outModel.nodes.clear();
            outModel.nodes.reserve(model.nodes.size());

            for (std::size_t nodeIndex = 0; nodeIndex < model.nodes.size(); ++nodeIndex)
            {
                const tinygltf::Node& gltfNode = model.nodes[nodeIndex];
                ModelNode node;
                node.name = gltfNode.name.empty()
                    ? ("node_" + std::to_string(nodeIndex))
                    : gltfNode.name;
                node.meshIndex = gltfNode.mesh;
                node.childIndices = gltfNode.children;

                if (!gltfNode.matrix.empty())
                {
                    node.usesMatrix = true;
                    CopyArray(gltfNode.matrix,
                              std::array<float, 16> {
                                  1.0f, 0.0f, 0.0f, 0.0f,
                                  0.0f, 1.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 1.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 1.0f
                              },
                              node.matrix);
                }

                CopyArray(gltfNode.translation,
                          std::array<float, 3> { 0.0f, 0.0f, 0.0f },
                          node.translation);
                CopyArray(gltfNode.rotation,
                          std::array<float, 4> { 0.0f, 0.0f, 0.0f, 1.0f },
                          node.rotation);
                CopyArray(gltfNode.scale,
                          std::array<float, 3> { 1.0f, 1.0f, 1.0f },
                          node.scale);

                outModel.nodes.push_back(std::move(node));
            }

            for (std::size_t nodeIndex = 0; nodeIndex < outModel.nodes.size(); ++nodeIndex)
            {
                for (const int childIndex : outModel.nodes[nodeIndex].childIndices)
                {
                    if (childIndex < 0 || childIndex >= static_cast<int>(outModel.nodes.size()))
                    {
                        throw std::runtime_error("Node child index out of range");
                    }

                    outModel.nodes[childIndex].parentIndex = static_cast<int>(nodeIndex);
                }
            }

            outModel.sceneRootNodes.clear();
            if (model.defaultScene >= 0 && model.defaultScene < static_cast<int>(model.scenes.size()))
            {
                outModel.sceneRootNodes = model.scenes[model.defaultScene].nodes;
            }
            else if (!model.scenes.empty())
            {
                outModel.sceneRootNodes = model.scenes.front().nodes;
            }

            if (outModel.sceneRootNodes.empty())
            {
                for (std::size_t nodeIndex = 0; nodeIndex < outModel.nodes.size(); ++nodeIndex)
                {
                    if (outModel.nodes[nodeIndex].parentIndex < 0)
                    {
                        outModel.sceneRootNodes.push_back(static_cast<int>(nodeIndex));
                    }
                }
            }
        }

        void LogCounts(const ModelAsset& modelAsset)
        {
            std::size_t primitiveCount = 0;
            std::size_t vertexCount = 0;
            std::size_t indexCount = 0;

            for (const ModelMesh& mesh : modelAsset.meshes)
            {
                primitiveCount += mesh.primitives.size();
                for (const ModelPrimitive& primitive : mesh.primitives)
                {
                    vertexCount += primitive.vertices.size();
                    indexCount += primitive.indices.size();
                }
            }

            Log::Info(kLogCategory,
                      "Loaded '%s': %zu nodes, %zu meshes, %zu primitives, %zu materials, %zu vertices, %zu indices.",
                      modelAsset.sourcePath.c_str(),
                      modelAsset.nodes.size(),
                      modelAsset.meshes.size(),
                      primitiveCount,
                      modelAsset.materials.size(),
                      vertexCount,
                      indexCount);
        }
    }

    bool LoadModelAsset(const std::string& absolutePath, ModelAsset& outModel)
    {
        tinygltf::TinyGLTF loader;
        tinygltf::Model model;
        std::string warnings;
        std::string errors;

        const bool loaded = loader.LoadBinaryFromFile(&model, &errors, &warnings, absolutePath);

        if (!warnings.empty())
        {
            Log::Warning(kLogCategory, "%s", warnings.c_str());
        }

        if (!loaded)
        {
            Log::Error(kLogCategory,
                       "Failed to load GLB '%s': %s",
                       absolutePath.c_str(),
                       errors.c_str());
            return false;
        }

        try
        {
            ModelAsset loadedModel;
            loadedModel.sourcePath = absolutePath;
            LoadMeshes(model, loadedModel);
            LoadMaterials(model, loadedModel);
            LoadNodes(model, loadedModel);
            LogCounts(loadedModel);
            outModel = std::move(loadedModel);
            return true;
        }
        catch (const std::exception& e)
        {
            Log::Error(kLogCategory,
                       "Failed to parse GLB '%s': %s",
                       absolutePath.c_str(),
                       e.what());
            return false;
        }
    }
}