#include "../Source/HellishFrontier/HFDrill.h"
#include <cassert>
#include <cstdio>

int main()
{
    FHFDrill Drill;
    assert(!Drill.Finished() && !Drill.TryFire());
    Drill.Reset(6);
    Drill.Advance(4.f);
    assert(!Drill.Running && Drill.Seconds == 0 && !Drill.Reload());

    // A miss starts the clock, but a stale or duplicate result cannot score.
    assert(Drill.TryFire());
    assert(Drill.Running && Drill.Rounds == 11 && Drill.Shots == 1);
    assert(!Drill.TryFire());
    Drill.Advance(FHFDrill::ShotInterval);
    Drill.Hit();
    assert(Drill.Hits == 0);
    assert(Drill.TryFire());
    Drill.Hit();
    Drill.Hit();
    assert(Drill.Accuracy() == 50 && Drill.HitLeft > 0.f);
    assert(Drill.Reload() && !Drill.Reload());
    Drill.Advance(1.f);
    assert(Drill.Reloading() && Drill.Rounds == 10 && !Drill.TryFire());
    Drill.Advance(0.5f);
    assert(Drill.Rounds == Drill.Capacity && Drill.HitLeft == 0.f);

    for (int Shot = 0; Shot < Drill.Capacity; ++Shot)
    {
        assert(Drill.TryFire());
        Drill.Advance(0.2f);
    }
    assert(!Drill.TryFire() && Drill.Rounds == 0 && Drill.Reload());
    Drill.Advance(Drill.ReloadSeconds);

    for (int Hit = 0; Hit < 5; ++Hit)
    {
        assert(Drill.TryFire());
        Drill.Hit();
        Drill.Advance(0.2f);
    }
    const float Final = Drill.Seconds;
    Drill.Advance(10.f);
    assert(Drill.Finished() && !Drill.Running && Drill.Seconds == Final);
    assert(Drill.Accuracy() == 32 && Drill.Hits == 6 && Drill.Shots == 19);
    assert(!Drill.Reload() && !Drill.TryFire());
    Drill.Reset(6);
    assert(!Drill.Running && !Drill.Finished() && !Drill.Accuracy());
    assert(Drill.Seconds == 0.f && Drill.Shots == 0 && Drill.Rounds == Drill.Capacity);
    Drill.Start();
    Drill.Advance(1.f);
    assert(Drill.Seconds == 1.f);
    assert(Drill.TryFire() && Drill.Reload());
    Drill.Reset(6);
    assert(!Drill.Reloading() && Drill.Cooldown == 0 && Drill.TryFire());
    std::puts("OK: start, cooldown, misses, reload, empty magazine, hits, accuracy, finish, retry.");
}
