// Engine/Resources/DifficultyConfigLoader.h
#pragma once
#include "Game/Difficulty/DifficultyConfig.h"
#include <string>
#include <optional>
#include <memory>

/**
 * DifficultyConfigLoader
 * ----------------------
 * SRP: Only responsible for loading/saving difficulty config from JSON files.
 * OCP: Can be extended with new loading formats without modifying existing code.
 */
class DifficultyConfigLoader {
public:
    virtual ~DifficultyConfigLoader() = default;
    
    /**
     * Load from JSON file
     * @param filepath Path to config file
     * @return DifficultyConfig if successful, std::nullopt if failed
     */
    virtual std::optional<DifficultyConfig> LoadFromFile(const std::string& filepath);
    
    /**
     * Save to JSON file
     * @param config Config to save
     * @param filepath Output path
     * @return true if successful
     */
    virtual bool SaveToFile(const DifficultyConfig& config, const std::string& filepath);
    
    /**
     * Create default configuration
     * @return Default difficulty settings
     */
    virtual DifficultyConfig CreateDefault();
};