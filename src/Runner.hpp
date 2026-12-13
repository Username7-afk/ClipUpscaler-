#pragma once
#include <windows.h>
#include <string>
#include <vector>

class ProcessRunner{
    public:

    static DWORD Run(const std::string &cmd)
    {
        STARTUPINFOA si{};
        si.cb = (sizeof(si));
        PROCESS_INFORMATION pi{};
        std::vector<char> cmdBuffer(cmd.begin(), cmd.end());
        cmdBuffer.push_back('\0');
        bool create = CreateProcessA(nullptr, cmdBuffer.data(), nullptr, nullptr, false, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
        if(!create)
        {
            return GetLastError();
        }
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD Exitcode = 0;
        GetExitCodeProcess(pi.hThread, &Exitcode);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return Exitcode;
    }
};