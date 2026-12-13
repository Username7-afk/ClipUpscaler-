#pragma once
#include <string>
#include <filesystem>
#include "Runner.hpp"
#include <cstdio>

template <size_t N>

struct XorString{
    char data[N]{};
    
    constexpr XorString(const char (&str)[N])
    {
        for(auto a = 0 ; a < N; a++)
        {
            data[a] = str[a] ^ (0x55 + a);
        }
    }

    std::string decrypt() const
    {
        char out[N]{};
        volatile uintptr_t key = 0x55;
        for(auto a = 0; a < N - 1; a++)
        {
            out[a] = data[a] ^ (key + a);
        }
        return std::string(out);
    }
};

#define XOR(s) (XorString<sizeof(s)>(s).decrypt())