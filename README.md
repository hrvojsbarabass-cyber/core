# core

Self-contained native GMod base. One project, one DLL. The runtime (interface
resolution, hooks, validation, ImGui) and your game logic compile into the same
image — no plugin boundary, no static lib, no build tool to learn.

## Build

```
cmake -S . -B build -A x64
cmake --build build --config Release
```

Drops `bin\core.dll`. Load it with any injector that runs the DLL thread
entry.

## Layout

| Path              | Role                                                       |
|-------------------|------------------------------------------------------------|
| `src/`            | Engine: runtime, hooks, render, SDK resolver (`src/sdk/`), core types (`src/core/`), interface definitions (`src/core/interfaces/`) |
| `sdk/`            | Typed, capability-gated game API (`sdk::Entities()`, `sdk::Cvars()`, ...) |
| `generated/`      | Generated constants (vtable RVAs, signatures, netvars) — do not hand-edit |
| `src/main.cpp`    | Your entry: `user::OnInit` / `OnFrame` / `OnPresent` / `OnShutdown` |
| `third_party/`    | Bundled MinHook + ImGui                                    |

## Writing your own feature

Implement the `user::` entry points in `src/main.cpp` (see `src/core/user.hpp`
for the contract). In `OnFrame` you get `CoreContext*` with capability-gated
services; in `OnPresent` you can draw with ImGui (context is ready).

```
void user::OnFrame(CoreContext* ctx) {
    if (!ctx->sdk.HasCapability(Capability::Entities)) return;
    for (C_BaseEntity e : sdk::Entities().All()) {
        // e.Origin(), e.As<C_BasePlayer>().Health(), ...
    }
}
```

Every dangerous call is gated and validated at runtime (`Memory::SafeVTableCall`
+ SEH): if something no longer matches the installed game build, the affected
API returns a safe default instead of crashing the host.

## Surviving a GMod update

A GMod update changes vtable slots and offsets, so the SDK must be regenerated
from the new DLLs. The extraction pipeline is **private** (`E:\tools\`, not in
this repo); `generated/` holds the last committed offsets. To refresh, run the
pipeline on the machine that owns it:

```
python E:\tools\run_pipeline.py --no-ida   # refresh generated/ + verify
```

A capability that fails validation is **disabled**, not a crash.
