#pragma once

#include <string_view>

void logMessage(std::string_view message);
void logErrorMessage(std::string_view functionName, long errorCode);
void initLogFile();
