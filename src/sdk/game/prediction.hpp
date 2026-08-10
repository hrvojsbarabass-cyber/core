#pragma once
#include <core/memory.hpp>
#include "usercmd.hpp"
#include <cstdint>
struct CBaseEntity;
struct IMoveHelper;
struct CMoveData;
class IPrediction {
public:
    void Update(int startframe, bool validframe, int incoming_acknowledged, int outgoing_command) {
        Memory::SafeVTableCallVoid(this, 3, startframe, validframe, incoming_acknowledged, outgoing_command);
    }
    bool InPrediction() {
        return Memory::SafeVTableCall<bool>(this, 14);
    }
    bool IsFirstTimePredicted() {
        return Memory::SafeVTableCall<bool>(this, 15);
    }
    void RunCommand(CBaseEntity* player, CUserCmd* command, IMoveHelper* move_helper) {
        Memory::SafeVTableCallVoid(this, 17, player, command, move_helper);
    }
    void SetupMove(CBaseEntity* player, CUserCmd* command, IMoveHelper* move_helper, CMoveData* move) {
        Memory::SafeVTableCallVoid(this, 18, player, command, move_helper, move);
    }
    void FinishMove(CBaseEntity* player, CUserCmd* command, CMoveData* move) {
        Memory::SafeVTableCallVoid(this, 19, player, command, move);
    }
};
