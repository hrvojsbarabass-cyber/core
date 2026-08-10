#include "verify.hpp"
#include <core/memory.hpp>
#include <core/interfaces/netvars.hpp>
#include <generated/client/offsets.hpp>
#include <generated/engine/offsets.hpp>
#include <generated/surface/offsets.hpp>
#include <generated/vstdlib/offsets.hpp>
#include <generated/vstdlib/convar.hpp>
#include "../console.hpp"
namespace SDK {
    namespace {
        struct IfaceCheck {
            Capability cap;
            const char* label;
            void**       ptr_slot;
            const char*  dll;
            uintptr_t    expected_vt;
            int          spot_slot;
        };
        uintptr_t ReadVTable(void* obj) {
            if (!obj || !Memory::IsValidPtr(obj)) return 0;
            uintptr_t vt = 0;
            if (!Memory::SafeReadInto(reinterpret_cast<uintptr_t>(obj), vt)) return 0;
            return vt;
        }
        bool VerifyIface(CoreContext* ctx, const IfaceCheck& c, Memory::Module& mod,
                         void* iface, SdkStatus& out) {
            int ci = static_cast<int>(c.cap);
            out.interfaces[ci] = iface;
            if (!iface || !Memory::IsValidPtr(iface)) {
                Log(LogLevel::Error, "[verify] %-12s: interface NULL", c.label);
                return false;
            }
            uintptr_t vt = ReadVTable(iface);
            if (!vt) {
                Log(LogLevel::Error, "[verify] %-12s: vtable read failed", c.label);
                return false;
            }
            uintptr_t vt_rva = vt - mod.base;
            out.vtable_rva[ci] = vt_rva;
            bool vt_ok = (c.expected_vt == 0) || (vt_rva == c.expected_vt);
            if (!vt_ok) {
                Log(LogLevel::Error,
                    "[verify] %-12s: vtable RVA mismatch got=%#llx expected=%#llx",
                    c.label, (unsigned long long)vt_rva, (unsigned long long)c.expected_vt);
                return false;
            }
            if (c.spot_slot >= 0) {
                uintptr_t fn = Memory::SafeRead<uintptr_t>(vt + c.spot_slot * sizeof(void*));
                if (!fn || !Memory::IsValidPtr((void*)fn) || !Memory::IsExecutable((void*)fn)) {
                    Log(LogLevel::Error,
                        "[verify] %-12s: spot slot %d not executable (rva=%#llx)",
                        c.label, c.spot_slot, (unsigned long long)(fn ? fn - mod.base : 0));
                    return false;
                }
                if (fn < mod.base || fn >= mod.base + mod.size) {
                    Log(LogLevel::Error,
                        "[verify] %-12s: spot slot %d outside %s", c.label, c.spot_slot, c.dll);
                    return false;
                }
            }
            Log(LogLevel::Info, "[verify] %-12s: vtable OK (rva %#llx)",
                         c.label, (unsigned long long)vt_rva);
            return true;
        }
    }
    void VerifyGenerated(CoreContext* ctx) {
        if (!ctx) return;
        SdkStatus& st = ctx->status;
        Memory::Modules& M = ctx->memory.modules;
        Log(LogLevel::Info, "[SDK VERIFY] start");
        IfaceCheck checks[] = {
            { Capability::Client,   "VClient017",          (void**)&ctx->sdk.client,
              "client.dll", generated::client::VClient017_vtable, 0 },
            { Capability::Entities, "EntityList003",       (void**)&ctx->sdk.entity_list,
              "client.dll", generated::client::VClientEntityList003_vtable, 0 },
            { Capability::Engine,   "VEngineClient015",    (void**)&ctx->sdk.engine,
              "engine.dll", generated::engine::VEngineClient015_vtable, 12  },
            { Capability::Surface,  "VGUI_Surface030",     (void**)&ctx->sdk.surface,
              "vguimatsurface.dll", generated::surface::VGUI_Surface030_vtable, 0 },
            { Capability::ConVars,  "VEngineCvar007",      (void**)&ctx->sdk.cvar.instance,
              "vstdlib.dll", generated::vstdlib::VEngineCvar007_vtable, 0 },
            { Capability::Trace,    "EngineTraceClient003",(void**)&ctx->sdk.engine_trace,
              "engine.dll", generated::engine::EngineTraceClient003_vtable, 4  },
            { Capability::ModelInfo,"VModelInfoClient006", (void**)&ctx->sdk.model_info,
              "engine.dll", generated::engine::VModelInfoClient006_vtable, 0 },
            { Capability::Prediction,"VClientPrediction001",(void**)&ctx->sdk.prediction,
              "client.dll", generated::client::VClientPrediction001_vtable, 14  },
        };
        for (auto& c : checks) {
            Memory::Module* mod = M.Find(c.dll);
            void* iface = *c.ptr_slot;
            if (!mod || !mod->Valid()) {
                Log(LogLevel::Error, "[verify] %-12s: module %s not resolved",
                             c.label, c.dll);
                continue;
            }
            st.ok[static_cast<int>(c.cap)] = VerifyIface(ctx, c, *mod, iface, st);
        }
        {
            ConVar* any = nullptr;
            if (ctx->sdk.cvar.instance && ctx->sdk.cvar.Find)
                any = ctx->sdk.cvar.Find("sv_cheats");
            bool convar_layout = false;
            if (any && Memory::IsValidPtr(any)) {
                uintptr_t vt = ReadVTable(any);
                if (vt) {
                    const int slots[] = {
                        generated::vstdlib::ConVar_GetFloat,
                        generated::vstdlib::ConVar_GetInt,
                        generated::vstdlib::ConVar_SetValueString,
                        generated::vstdlib::ConVar_SetValueFloat,
                        generated::vstdlib::ConVar_SetValueInt,
                    };
                    convar_layout = true;
                    for (int s : slots) {
                        uintptr_t fn = Memory::SafeRead<uintptr_t>(vt + s * sizeof(void*));
                        bool ok = fn && Memory::IsValidPtr((void*)fn)
                               && Memory::IsExecutable((void*)fn);
                        if (!ok) {
                            Log(LogLevel::Error,
                                "[verify] ConVar layout: slot %d not executable (%p)", s,
                                (void*)fn);
                            convar_layout = false;
                            break;
                        }
                    }
                    if (convar_layout) {
                        const char* where = "[other]";
                        if (Memory::IsInModule((void*)vt, "vstdlib.dll")) where = "[vstdlib]";
                        else if (Memory::IsInModule((void*)vt, "engine.dll")) where = "[engine]";
                        Log(LogLevel::Info,
                            "[verify] ConVar: vtable %p %s, 5 slots executable", (void*)vt, where);
                    }
                }
            }
            if (!convar_layout)
                Log(LogLevel::Error, "[verify] ConVar: layout check FAILED");
            else
                Log(LogLevel::Info, "[verify] ConVar: layout OK (5 slots)");
            st.ok[static_cast<int>(Capability::ConVars)] =
                st.ok[static_cast<int>(Capability::ConVars)] && convar_layout;
        }
        {
            bool netvars_ok = ctx->sdk.netvars != nullptr;
            if (netvars_ok) {
                const char* probes[][2] = {
                    { "DT_BaseEntity", "m_vecOrigin" },
                    { "DT_BasePlayer", "m_iHealth"   },
                    { "DT_BasePlayer", "m_hActiveWeapon" },
                };
                for (auto& p : probes) {
                    if (ctx->sdk.netvars->GetOffset(p[0], p[1]) < 0) {
                        Log(LogLevel::Error, "[verify] netvars: %s.%s missing",
                                     p[0], p[1]);
                        netvars_ok = false;
                        break;
                    }
                }
            }
            if (!netvars_ok)
                Log(LogLevel::Error, "[verify] Netvars: check FAILED");
            else
                Log(LogLevel::Info, "[verify] Netvars: OK (probe props resolved)");
            st.ok[static_cast<int>(Capability::Netvars)] = netvars_ok;
        }
        st.ok[static_cast<int>(Capability::GlobalVars)] =
            ctx->runtime.globals != nullptr;
        Log(LogLevel::Info, "===============================");
        Log(LogLevel::Info, "  [SDK VERIFY] report");
        for (int i = 0; i < static_cast<int>(Capability::Count); i++) {
            const char* name = "";
            switch (static_cast<Capability>(i)) {
                case Capability::Client:     name = "client";       break;
                case Capability::Entities:   name = "entities";     break;
                case Capability::Engine:     name = "engine";       break;
                case Capability::Surface:    name = "surface";      break;
                case Capability::ConVars:    name = "convars";      break;
                case Capability::Trace:      name = "trace";        break;
                case Capability::ModelInfo:  name = "model_info";   break;
                case Capability::Prediction: name = "prediction";   break;
                case Capability::Netvars:    name = "netvars";      break;
                case Capability::GlobalVars: name = "global_vars";  break;
                default: break;
            }
            Log(LogLevel::Info, "  %-12s: %s",
                         name, st.ok[i] ? "OK" : "FAILED");
        }
        Log(LogLevel::Info, "===============================");
        if (st.All())
            Log(LogLevel::Info, "[verify] ALL CAPABILITIES OK");
        else
            Log(LogLevel::Warn,
                "[verify] some capabilities disabled (degradation mode active)");
    }
}
