#include "logging.h"

#include <windows.h>
#include <fstream>
#include <filesystem>
#include <string>

std::ofstream logFile;

void logMessage(std::string_view message) {
    if (!logFile.is_open())
        return;

    SYSTEMTIME time;
    GetLocalTime(&time);

    char timestamp[32];
    sprintf_s(timestamp, "%04d-%02d-%02d %02d:%02d:%02d",
        time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);

    logFile << "[" << timestamp << "] " << message << std::endl;
}

void logErrorMessage(std::string_view functionName, long errorCode) {
    logMessage("Error " + std::to_string(errorCode) + ": " + std::string(functionName) + " call failed!");
}

void initLogFile() {
    // wide version so a non-ASCII install path (e.g. a username with accents) still resolves
    wchar_t exePath[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, exePath, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
        return;

    // log lives next to the executable
    std::filesystem::path logPath(exePath);
    logPath.replace_extension(".log");

    logFile.open(logPath, std::ios::app);
}
