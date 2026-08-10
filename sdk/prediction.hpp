#pragma once
#include <sdk/sdk.hpp>
#include <sdk/services.hpp>
#include <sdk/game/prediction.hpp>
#include <sdk/game/usercmd.hpp>
namespace sdk {
class PredictionAPI {
public:
    bool Available() const { return Pred() != nullptr; }
    bool InPrediction() const {
        IPrediction* p = Pred();
        return p ? p->InPrediction() : false;
    }
    bool IsFirstTimePredicted() const {
        IPrediction* p = Pred();
        return p ? p->IsFirstTimePredicted() : false;
    }
    void RunCommand(CBaseEntity* player, CUserCmd* command, IMoveHelper* move_helper) {
        if (IPrediction* p = Pred()) p->RunCommand(player, command, move_helper);
    }
    void SetupMove(CBaseEntity* player, CUserCmd* command, IMoveHelper* move_helper, CMoveData* move) {
        if (IPrediction* p = Pred()) p->SetupMove(player, command, move_helper, move);
    }
    void FinishMove(CBaseEntity* player, CUserCmd* command, CMoveData* move) {
        if (IPrediction* p = Pred()) p->FinishMove(player, command, move);
    }
private:
    IPrediction* Pred() const {
        if (!sdk::HasCapability(Capability::Prediction)) return nullptr;
        SdkServices* svc = Services();
        return svc ? svc->prediction : nullptr;
    }
};
inline PredictionAPI& Prediction() {
    static PredictionAPI api;
    return api;
}
}
