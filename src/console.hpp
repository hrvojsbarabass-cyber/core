#pragma once
enum class LogLevel { Info, Warn, Error };
void Log(LogLevel level, const char* fmt, ...);
void InitConsole();
void CloseConsole();
