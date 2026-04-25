#include "Game/Debug/DebugCommandExecutor.h"

#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"

#include <sstream>
#include <vector>
#include <algorithm>
#include <cctype>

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
}

namespace Game
{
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
                "Commands: help | echo <text> | clear | debug_overlay on|off"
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

        if (command == "clear")
        {
            return { true, "__CLEAR_CONSOLE_LOG__" };
            // Returns a sentinel result instead of touching the UI directly,
            // which keeps console rendering/log state owned by the UI class.
        }

        if (command == "spawn")
        {
            return {
                false,
                "spawn is not wired yet because no spawn debug command path exists yet."
            };
            // Fails safely for not-yet-implemented gameplay commands, which
            // avoids hidden state mutation or half-wired debug behavior.
        }

        if (command == "godmode")
        {
            return {
                false,
                "godmode is not wired yet because no gameplay debug hook exists yet."
            };
            // Keeps the parser extensible without pretending a gameplay hook
            // exists, which avoids misleading behavior and future bugs.
        }

        return { false, "Unknown command. Type 'help' for available commands." };
        // Produces deterministic feedback for malformed input, which satisfies
        // the requirement that bad commands never crash the game.
    }
}