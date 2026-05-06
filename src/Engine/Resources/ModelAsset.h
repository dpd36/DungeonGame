#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Game
{
    struct ModelVertex
    {
        std::array<float, 3> position { 0.0f, 0.0f, 0.0f };
        std::array<float, 3> normal { 0.0f, 0.0f, 0.0f };
        std::array<float, 2> texcoord0 { 0.0f, 0.0f };
        std::array<float, 4> tangent { 0.0f, 0.0f, 0.0f, 1.0f };
    };

    struct ModelPrimitive
    {
        std::string name;
        std::vector<ModelVertex> vertices;
        std::vector<std::uint32_t> indices;
        int materialIndex = -1;
        bool hasNormals = false;
        bool hasTexcoord0 = false;
        bool hasTangents = false;
    };

    struct ModelMesh
    {
        std::string name;
        std::vector<ModelPrimitive> primitives;
    };

    struct ModelMaterial
    {
        std::string name;
        std::array<float, 4> baseColorFactor { 1.0f, 1.0f, 1.0f, 1.0f };
        std::array<float, 3> emissiveFactor { 0.0f, 0.0f, 0.0f };
        float metallicFactor = 1.0f;
        float roughnessFactor = 1.0f;
        std::string alphaMode = "OPAQUE";
        float alphaCutoff = 0.5f;
        bool doubleSided = false;
    };

    struct ModelNode
    {
        std::string name;
        int parentIndex = -1;
        std::vector<int> childIndices;
        int meshIndex = -1;
        bool usesMatrix = false;
        std::array<float, 16> matrix {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
        std::array<float, 3> translation { 0.0f, 0.0f, 0.0f };
        std::array<float, 4> rotation { 0.0f, 0.0f, 0.0f, 1.0f };
        std::array<float, 3> scale { 1.0f, 1.0f, 1.0f };
    };

    struct ModelAsset
    {
        std::string sourcePath;
        std::vector<ModelNode> nodes;
        std::vector<int> sceneRootNodes;
        std::vector<ModelMesh> meshes;
        std::vector<ModelMaterial> materials;
    };
}