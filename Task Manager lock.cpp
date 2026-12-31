/*
 * Task Manager lock.cpp
 * Copyright (c) 2026 adam223
 * Licensed under the MIT License. See LICENSE file.
 */

#include <windows.h>
#include <tlhelp32.h>
#include <process.h>
#include <cstring>
#include <string>
#include <fstream>
#include <memory>

struct HandleDeleter {
    void operator()(HANDLE h) const { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
};
using ScopedHandle = std::unique_ptr<void, HandleDeleter>;

bool SetRegDword(HKEY root, const char* subKey, const char* name, DWORD value) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExA(root, subKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
        return false;
    BOOL ok = RegSetValueExA(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value)) == ERROR_SUCCESS;
    RegCloseKey(hKey);
    return ok;
}

bool SetRegString(HKEY root, const char* subKey, const char* name, const std::string& value) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExA(root, subKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
        return false;
    BOOL ok = RegSetValueExA(hKey, name, 0, REG_SZ,
                             reinterpret_cast<const BYTE*>(value.c_str()),
                             static_cast<DWORD>(value.size() + 1)) == ERROR_SUCCESS;
    RegCloseKey(hKey);
    return ok;
}

void DeleteRegValue(HKEY root, const char* subKey, const char* name) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(root, subKey, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        RegDeleteValueA(hKey, name);
        RegCloseKey(hKey);
    }
}

std::string GetExePath() {
    char path[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return {};
    return std::string(path, len);
}

void HideConsole() {
    if (HWND hwnd = GetConsoleWindow())
        ShowWindow(hwnd, SW_HIDE);
}

void KillTaskManager() {
    ScopedHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snapshot) return;

    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);
    if (!Process32First(snapshot.get(), &pe)) return;

    const DWORD ownPid = GetCurrentProcessId();
    do {
        if (pe.th32ProcessID != ownPid && _stricmp(pe.szExeFile, "taskmgr.exe") == 0) {
            ScopedHandle hProcess(OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pe.th32ProcessID));
            if (hProcess) TerminateProcess(hProcess.get(), 0);
        }
    } while (Process32Next(snapshot.get(), &pe));
}

void CleanupAndExit() {
    DeleteRegValue(HKEY_CURRENT_USER, R"(Software\Microsoft\Windows\CurrentVersion\Run)", "SystemUpdateService");
    SetRegDword(HKEY_CURRENT_USER, R"(Software\Microsoft\Windows\CurrentVersion\Policies\System)", "DisableTaskMgr", 0);

    std::string exe = GetExePath();
    if (!exe.empty()) {
        char temp[MAX_PATH];
        DWORD len = GetTempPathA(MAX_PATH, temp);
        if (len > 0 && len < MAX_PATH) {
            std::string batPath = std::string(temp, len) + "cleanup.bat";
            std::ofstream bat(batPath);
            if (bat) {
                bat << "@echo off\n"
                    << "timeout /t 1 /nobreak >nul\n"
                    << ":wait\n"
                    << "if exist \"" << exe << "\" (timeout /t 1 /nobreak >nul & goto wait)\n"
                    << "del \"" << exe << "\"\n"
                    << "del \"%~f0\"\n";
                bat.close();
                ShellExecuteA(nullptr, "open", batPath.c_str(), nullptr, nullptr, SW_HIDE);
            }
        }
    }
    exit(0);
}

unsigned int __stdcall EscListener(void*) {
    bool wasPressed = false;
    while (true) {
        bool pressed = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
        if (pressed && !wasPressed) CleanupAndExit();
        wasPressed = pressed;
        Sleep(30);
    }
    return 0;
}

int main() {
    ScopedHandle mutex(CreateMutexA(nullptr, TRUE, "Local\\SystemUpdateService"));
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    std::string exe = GetExePath();
    if (exe.empty()) return 1;

    HideConsole();
    SetRegString(HKEY_CURRENT_USER, R"(Software\Microsoft\Windows\CurrentVersion\Run)", "SystemUpdateService", exe);
    SetRegDword(HKEY_CURRENT_USER, R"(Software\Microsoft\Windows\CurrentVersion\Policies\System)", "DisableTaskMgr", 1);

    ScopedHandle thread(reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, EscListener, nullptr, 0, nullptr)));
    if (!thread) return 1;

    while (true) {
        KillTaskManager();
        Sleep(100);
    }
}
