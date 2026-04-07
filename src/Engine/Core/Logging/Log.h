#pragma once
#include <iostream>
#include <string>
#include <cstdarg>

namespace Log
{
    // ---------------------------------------------------------------------
    // Internal helper: printf-style formatting into a std::string
    // ---------------------------------------------------------------------
    inline std::string Format(const char* fmt, va_list args)
    {
        char buffer[1024];
        vsnprintf(buffer, sizeof(buffer), fmt, args);
        buffer[sizeof(buffer) - 1] = '\0';
        return std::string(buffer);
    }

    // ---------------------------------------------------------------------
    // CATEGORY + FORMAT versions
    // ---------------------------------------------------------------------
    inline void Error(const std::string& category, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        std::string msg = Format(fmt, args);
        va_end(args);

        std::cout << "[Error][" << category << "] " << msg << std::endl;
    }

    inline void Debug(const std::string& category, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        std::string msg = Format(fmt, args);
        va_end(args);

        std::cout << "[Debug][" << category << "] " << msg << std::endl;
    }

    inline void Info(const std::string& category, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        std::string msg = Format(fmt, args);
        va_end(args);

        std::cout << "[Info][" << category << "] " << msg << std::endl;
    }

    // ---------------------------------------------------------------------
    // SIMPLE (single-string) versions remain for convenience
    // ---------------------------------------------------------------------
    inline void Error(const std::string& msg)
    {
        std::cout << "[Error] " << msg << std::endl;
    }

    inline void Debug(const std::string& msg)
    {
        std::cout << "[Debug] " << msg << std::endl;
    }

    inline void Info(const std::string& msg)
    {
        std::cout << "[Info] " << msg << std::endl;
    }

    inline void Warning(const std::string& category, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        std::string msg = Format(fmt, args);
        va_end(args);

        std::cout << "[Warning][" << category << "] " << msg << std::endl;
    }

    inline void Warning(const std::string& msg)
    {
        std::cout << "[Warning] " << msg << std::endl;
    }

} // namespace Log
