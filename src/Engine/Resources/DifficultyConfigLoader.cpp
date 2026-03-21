// Engine/Resources/DifficultyConfigLoader.cpp
#include "Engine/Resources/DifficultyConfigLoader.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

using json = nlohmann::json;

std::optional<DifficultyConfig> DifficultyConfigLoader::LoadFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[Difficulty] Failed to open config file: " << filepath << std::endl;
        return std::nullopt;
    }
    
    try {
        json j;
        file >> j;
        
        DifficultyConfig config;
        
        // Load with defaults if values missing
        config.platformDensity = j.value("platformDensity", 0.5f);
        config.gapFrequency = j.value("gapFrequency", 0.3f);
        config.verticalVariation = j.value("verticalVariation", 0.4f);
        config.hazardFrequency = j.value("hazardFrequency", 0.2f);
        config.minChunkDifficulty = j.value("minChunkDifficulty", 0.0f);
        config.maxChunkDifficulty = j.value("maxChunkDifficulty", 1.0f);
        
        // Ensure values are valid
        config.Clamp();
        
        std::cout << "[Difficulty] Loaded config: "
                  << "platformDensity=" << config.platformDensity
                  << ", gapFrequency=" << config.gapFrequency
                  << ", hazardFrequency=" << config.hazardFrequency << std::endl;
        
        return config;
    }
    catch (const std::exception& e) {
        std::cerr << "[Difficulty] Error parsing config: " << e.what() << std::endl;
        return std::nullopt;
    }
}

bool DifficultyConfigLoader::SaveToFile(const DifficultyConfig& config, const std::string& filepath) {
    json j;
    j["platformDensity"] = config.platformDensity;
    j["gapFrequency"] = config.gapFrequency;
    j["verticalVariation"] = config.verticalVariation;
    j["hazardFrequency"] = config.hazardFrequency;
    j["minChunkDifficulty"] = config.minChunkDifficulty;
    j["maxChunkDifficulty"] = config.maxChunkDifficulty;
    
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    file << j.dump(4); // Pretty print with 4 spaces
    return true;
}

DifficultyConfig DifficultyConfigLoader::CreateDefault() {
    return DifficultyConfig(); // Uses default constructor values
}