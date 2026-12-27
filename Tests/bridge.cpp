// Build from the repository root with Clang + LLD 19 (no WASI SDK needed):
// clang++ --target=wasm32 -std=c++20 -Oz -fvisibility=default -fvisibility-inlines-hidden -mbulk-memory -fno-exceptions -fno-rtti -nostdlib -Wl,--no-entry,--export-dynamic,--strip-all Tests/bridge.cpp -o Tools/Playtest/drill.wasm
// The bridge exposes just the single-player rules. Time values are in seconds.
#include "../Source/HellishFrontier/HFDrill.h"

static FHFDrill Game;

extern "C"
{
    void reset(int Targets) { Game.Reset(Targets); }
    void start() { Game.Start(); }
    void advance(float Delta) { Game.Advance(Delta); }
    int reload() { return Game.Reload(); }
    int tryFire() { return Game.TryFire(); }
    void hit() { Game.Hit(); }
    int finished() { return Game.Finished(); }
    int rounds() { return Game.Rounds; }
    float seconds() { return Game.Seconds; }
    int accuracy() { return Game.Accuracy(); }
    float hitLeft() { return Game.HitLeft; }
    float reloadLeft() { return Game.ReloadLeft; }
    int hits() { return Game.Hits; }
    int shots() { return Game.Shots; }
}
