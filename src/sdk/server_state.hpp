#pragma once
#include "../console.hpp"
#include "interfaces.hpp"
namespace ServerState {
    enum class State {
        Offline,
        Connecting,
        InGame
    };
    inline State g_Current = State::Offline;
    inline State g_Wanted  = State::Offline;
    inline int   g_Stable  = 0;
    inline bool  g_InGame  = false;
    static constexpr int MAX_GLOBALS_RETRY_FRAMES = 330;
    inline int g_globalsRetryFrames = 0;
    static constexpr int REQUIRED_STABLE_FRAMES = 3;
    static State DetermineWanted() {
        auto eng = SDK::g_Interfaces.Engine;
        if (!eng) return State::Offline;
        bool connected = eng->IsConnected();
        bool ingame    = eng->IsInGame();
        if (!connected) return State::Offline;
        if (!ingame)    return State::Connecting;
        return State::InGame;
    }
    static void OnGameEnter() {
        Log(LogLevel::Info, "[state] OnGameEnter");
        g_globalsRetryFrames = 0;
        SDK::ResolveRuntime();
    }
    static void OnGameLeave() {
        Log(LogLevel::Info, "[state] OnGameLeave");
        SDK::InvalidateRuntime();
    }
    static void OnFrame() {
        auto eng = SDK::g_Interfaces.Engine;
        if (!eng) return;
        State wanted = DetermineWanted();
        if (wanted == State::InGame && SDK::GlobalVars == nullptr) {
            if (g_globalsRetryFrames < MAX_GLOBALS_RETRY_FRAMES) {
                g_globalsRetryFrames++;
                SDK::RetryResolveRuntime();
            } else if (g_globalsRetryFrames == MAX_GLOBALS_RETRY_FRAMES) {
                g_globalsRetryFrames++;
                Log(LogLevel::Warn,
                    "[globals] UNAVAILABLE (not resolved within %d frames; deferred)",
                    MAX_GLOBALS_RETRY_FRAMES);
            }
        }
        if (wanted == g_Wanted) {
            g_Stable++;
        } else {
            g_Wanted = wanted;
            g_Stable = 0;
            return;
        }
        if (g_Stable < REQUIRED_STABLE_FRAMES) return;
        if (wanted == g_Current) return;
        State prev = g_Current;
        g_Current = wanted;
        Log(LogLevel::Info, "[state] %d -> %d (stable=%d)",
            (int)prev, (int)wanted, g_Stable);
        if (wanted == State::InGame && prev != State::InGame) {
            OnGameLeave();
            OnGameEnter();
        } else if (wanted == State::Offline && prev != State::Offline) {
            OnGameLeave();
        }
    }
    static bool IsInGame() {
        return g_Current == State::InGame;
    }
};
