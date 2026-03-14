#pragma once
#include <iostream>
#include <string>

namespace Log
{
    inline void Error(const std::string& msg)
    {
        std::cout << "[Error] " << msg << std::endl;
    }

    inline void Debug(const std::string& msg)
    {
        std::cout << "[Debug] " << msg << std::endl;
    }
}