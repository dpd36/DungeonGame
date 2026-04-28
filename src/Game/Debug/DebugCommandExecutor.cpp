#include "Game/Debug/DebugCommandExecutor.h"
#include "Game/Debug/DebugContext.h"

#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"

#include <sstream>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
    static std::string TrimCopy(const std::string& value)
    {
        const auto first = std::find_if_not(value.begin(), value.end(),
            [](unsigned char ch) { return std::isspace(ch) != 0; });

        const auto last = std::find_if_not(value.rbegin(), value.rend(),
            [](unsigned char ch) { return std::isspace(ch) != 0; }).base();

        if (first >= last)
            return "";

        return std::string(first, last);
    }

    static std::vector<std::string> Tokenize(const std::string& text)
    {
        std::istringstream stream(text);
        std::vector<std::string> tokens;
        std::string token;

        while (stream >> token)
            tokens.push_back(token);

        return tokens;
    }
        static bool TryParseInt(const std::string& text, int& outValue)
    {
        char* end = nullptr;
        const long value = std::strtol(text.c_str(), &end, 10);

        if (end == text.c_str() || *end != '\0')
            return false;

        outValue = static_cast<int>(value);
        return true;
    }
}

namespace Game
{
        void DebugCommandExecutor::SetSpawnHandler(SpawnHandler handler)
    {
        m_spawnHandler = std::move(handler);
        // WHAT: Stores the callback used by the spawn command.
        // WHY: Keeps the command system decoupled from ECS and SpawnConductor.
    }
    DebugCommandResult DebugCommandExecutor::Execute(const std::string& commandText)
    {
        const std::string trimmed = TrimCopy(commandText);
        const std::vector<std::string> tokens = Tokenize(trimmed);

        if (tokens.empty())
        {
            return { false, "No command entered." };
            // Rejects empty submissions cleanly, which prevents malformed
            // console input from doing anything unpredictable.
        }

        const std::string& command = tokens[0];

        if (command == "help")
        {
            return {
                true,
        "Commands:\n"
        "  help\n"
        "  echo <text>\n"
        "  clear\n"
        "  debug_overlay on|off\n"
        "  debug on|off\n"
        "  godmode on|off\n"
        "  nodamage on|off\n"
        "  spawn <entityType> [count] [level]"
            };
            // Exposes a minimal deterministic command surface, which gives
            // developers discoverability without overengineering the system.
        }

        if (command == "echo")
        {
            const std::string echoed =
                (trimmed.size() > 5) ? trimmed.substr(5) : "";

            return { true, echoed.empty() ? "(empty)" : echoed };
            // Confirms the command pipeline works end-to-end, which helps
            // validate the console before wiring riskier debug actions.
        }
         if (command == "clear")
        {
            return { true, "__CLEAR_CONSOLE_LOG__" };
        }

        if (command == "debug_overlay")
        {
            if (tokens.size() != 2)
            {
                return { false, "Usage: debug_overlay on|off" };
            }

            auto& config = Game::DebugConfig::Get();

            if (tokens[1] == "on")
            {
                config.editor.showDebugOverlay = true;
                Game::DebugOverlay::Get().ApplyConfig(config);

                return { true, "Debug overlay enabled." };
                // Routes debug toggles through existing debug config/overlay,
                // which respects your established debug architecture.
            }

            if (tokens[1] == "off")
            {
                config.editor.showDebugOverlay = false;
                Game::DebugOverlay::Get().ApplyConfig(config);

                return { true, "Debug overlay disabled." };
                // Uses the same central config path for turning visuals off,
                // which avoids ad hoc rendering flags and architecture drift.
            }

            return { false, "Usage: debug_overlay on|off" };
        }

        if (command == "debug")
        {
            if (tokens.size() != 2)
                return { false, "Usage: debug on|off" };

            if (tokens[1] == "on")
            {
                DebugContext::debugEnabled = true;
                return { true, "Debug mode enabled." };
            }

            if (tokens[1] == "off")
            {
                DebugContext::debugEnabled = false;
                return { true, "Debug mode disabled." };
            }

            return { false, "Usage: debug on|off" };
        }

        if (command == "godmode")
        {
            if (tokens.size() != 2)
                return { false, "Usage: godmode on|off" };

            if (tokens[1] == "on")
            {
                DebugContext::godmode = true;
                return { true, "Godmode enabled." };
            }

            if (tokens[1] == "off")
            {
                DebugContext::godmode = false;
                return { true, "Godmode disabled." };
            }

            return { false, "Usage: godmode on|off" };
        }

        if (command == "nodamage")
        {
            if (tokens.size() != 2)
                return { false, "Usage: nodamage on|off" };

            if (tokens[1] == "on")
            {
                DebugContext::noDamage = true;
                return { true, "NoDamage enabled." };
            }

            if (tokens[1] == "off")
            {
                DebugContext::noDamage = false;
                return { true, "NoDamage disabled." };
            }

            return { false, "Usage: nodamage on|off" };
        }

                if (command == "spawn")
        {
            if (!DebugContext::debugEnabled)
            {
                return { false, "Error: Debug mode must be enabled before spawning." };
            }

            if (tokens.size() < 2 || tokens.size() > 4)
            {
                return { false, "Usage: spawn <entityType> [count] [level]" };
            }

            const std::string& entityType = tokens[1];

            int count = 1;
            int level = 1;

            if (tokens.size() >= 3 && !TryParseInt(tokens[2], count))
            {
                return { false, "Error: count must be a number." };
            }

            if (tokens.size() >= 4 && !TryParseInt(tokens[3], level))
            {
                return { false, "Error: level must be a number." };
            }

            if (count < 1 || count > 50)
            {
                return { false, "Error: count must be between 1 and 50." };
            }

            if (level < 1 || level > 4)
            {
                return {
                    false,
                    "Error: Level " + std::to_string(level) +
                    " is out of range (valid: 1-4)."
                };
            }

            if (!m_spawnHandler)
            {
                return { false, "Error: spawn system is not available." };
            }

            return m_spawnHandler(entityType, count, level);
            // WHAT: Delegates actual spawning to GameControlLoop.
            // WHY: Keeps entity creation routed through the existing ECS spawn pipeline.
        }

        return { false, "Unknown command. Type 'help' for available commands." };
    }
}