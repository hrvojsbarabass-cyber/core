#include "console.hpp"
#include <Windows.h>
#include <cstdio>
#include <cstdarg>
#include <ctime>
static FILE* g_ConsoleFp = nullptr;
static FILE* g_LogFile = nullptr;
void InitConsole() {
    AllocConsole();
    freopen_s(&g_ConsoleFp, "CONOUT$", "w", stdout);
    freopen_s(&g_ConsoleFp, "CONIN$", "r", stdin);
    SetConsoleTitleA("core");
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    char* last = strrchr(path, '\\');
    if (last) *last = 0;
    strcat_s(path, "\\core.log");
    fopen_s(&g_LogFile, path, "a");
    if (g_LogFile) {
        setvbuf(g_LogFile, nullptr, _IONBF, 0);
    }
}
void CloseConsole() {
    if (g_LogFile) { fclose(g_LogFile); g_LogFile = nullptr; }
    if (g_ConsoleFp) { fclose(g_ConsoleFp); g_ConsoleFp = nullptr; }
    FreeConsole();
}
static const char* LevelTag(LogLevel level) {
    switch (level) {
        case LogLevel::Info:  return "I";
        case LogLevel::Warn:  return "W";
        case LogLevel::Error: return "E";
    }
    return "?";
}
static WORD LevelColor(LogLevel level) {
    switch (level) {
        case LogLevel::Info:  return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
        case LogLevel::Warn:  return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case LogLevel::Error: return FOREGROUND_RED | FOREGROUND_INTENSITY;
    }
    return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
}
void Log(LogLevel level, const char* fmt, ...) {
    char timebuf[32] = {};
    time_t now = time(nullptr);
    struct tm local;
    localtime_s(&local, &now);
    strftime(timebuf, sizeof(timebuf), "%H:%M:%S", &local);
    va_list args;
    va_start(args, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, LevelColor(level));
    printf("[%s][%s] %s\n", timebuf, LevelTag(level), buf);
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    if (g_LogFile) {
        fprintf(g_LogFile, "[%s][%s] %s\n", timebuf, LevelTag(level), buf);
    }
    char dbgbuf[1152];
    snprintf(dbgbuf, sizeof(dbgbuf), "[core][%s][%s] %s\n", timebuf, LevelTag(level), buf);
    OutputDebugStringA(dbgbuf);
}
