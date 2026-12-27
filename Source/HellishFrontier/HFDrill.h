// Independent of Unreal, so this rule set can be exercised by Tests/drill.cpp.
#pragma once

class FHFDrill
{
public:
    static constexpr int Capacity = 12;
    static constexpr float ReloadSeconds = 1.45f;
    static constexpr float ShotInterval = 0.115f;
    static constexpr float HitSeconds = 0.19f;

    int TargetCount = 0;
    int Hits = 0;
    int Shots = 0;
    int Rounds = Capacity;
    float Seconds = 0.f;
    float ReloadLeft = 0.f;
    float HitLeft = 0.f;
    float Cooldown = 0.f;
    bool Running = false;

    bool Finished() const { return TargetCount > 0 && Hits == TargetCount; }
    bool Reloading() const { return ReloadLeft > 0.f; }
    int Accuracy() const { return Shots > 0 ? (100 * Hits + Shots / 2) / Shots : 0; }

    void Reset(int Targets)
    {
        *this = FHFDrill{};
        TargetCount = Targets > 0 ? Targets : 0;
    }

    void Start()
    {
        Running = TargetCount > 0 && !Finished();
    }

    void Advance(float Delta)
    {
        if (Delta <= 0.f) return;
        if (Running) Seconds += Delta;
        Cooldown = Cooldown > Delta ? Cooldown - Delta : 0.f;
        if (Cooldown == 0.f) PendingTrace = false;
        HitLeft = HitLeft > Delta ? HitLeft - Delta : 0.f;
        if (Reloading())
        {
            ReloadLeft = ReloadLeft > Delta ? ReloadLeft - Delta : 0.f;
            if (!Reloading()) Rounds = Capacity;
        }
    }

    bool Reload()
    {
        if (Reloading() || Rounds == Capacity || Finished()) return false;
        ReloadLeft = ReloadSeconds;
        return true;
    }

    bool TryFire()
    {
        if (!TargetCount || Finished() || Cooldown > 0.f || Reloading() || !Rounds) return false;
        Start();
        --Rounds;
        ++Shots;
        Cooldown = ShotInterval;
        PendingTrace = true;
        return true;
    }

    // Called only after a successful trace against a still-active plate.
    void Hit()
    {
        if (!Running || !PendingTrace || Hits >= TargetCount) return;
        PendingTrace = false;
        ++Hits;
        HitLeft = HitSeconds;
        if (Finished()) Running = false;
    }

private:
    bool PendingTrace = false;
};
