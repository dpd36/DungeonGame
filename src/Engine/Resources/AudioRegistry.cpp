#include "AudioRegistry.h"
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::unordered_map<std::string, AudioEntry> AudioRegistry::s_sfx;
std::unordered_map<std::string, AudioEntry> AudioRegistry::s_music;

bool AudioRegistry::LoadFromJson(const std::string& fullPath)
{
}

std::optional<AudioEntry> AudioRegistry::GetSfx(const std::string& id)
{
}

std::optional<AudioEntry> AudioRegistry::GetMusic(const std::string& id)
{
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllSfx()
{
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllMusic()
{
}