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

#include "../Source/HellishFrontier/HFTraining.h"
static FHFTraining Run;
extern "C"
{
    void begin(int Stage,int Tour) { Run.Begin(Stage);Run.Exploring=Tour!=0; }
    int kit(int Mask) { return Run.SetKit(Mask); }
    int knife() { return Run.Knife(); }
    int stab(int I,float Meters) { return Run.Stab(I,Meters); }
    int heal() { return Run.StartHeal(); }
    int toss(float Yaw,float Pitch) { return Run.ThrowGrenade(Yaw,Pitch); }
    void resume() { Run.Continue(); }
    void resolveEnemy(int I,int Clear) { Run.ResolveEnemy(I,Clear!=0); }
    float originX(int Stage) { return Run.OriginX(Stage); }
    float originY(int Stage) { return Run.OriginY(Stage); }
    void move(float Dt,float X,float Y,float Yaw,int Sprint) { Run.Move(Dt,X,Y,Yaw,Sprint!=0); }
    void equip(int Gun,int Sight,int Quiet) { Run.Equip(Gun,Sight,Quiet!=0); }
    void adjustZoom(int Delta) { Run.AdjustZoom(Delta); }
    void toggleSuppressor() { Run.ToggleSuppressor(); }
    float attachmentLeft() { return Run.AttachmentLeft; }
    int shoot() { return Run.Fire(); }
    void contact(int I) { Run.Hit(I); }
    void jump() { Run.Jump(); }
    void use() { Run.Use(); }
    void slide() { Run.Duck(); }
    int threat() { return Run.Threat(); }
    void mag() { Run.Reload(); }
    float drop(float D) { return Run.Drop(D); }
    float drift(float D) { return Run.Drift(D); }

    // Packed copy avoids relying on the platform's bool and struct layout.
    const float* snapshot()
    {
        constexpr int Header=46, Marks=6*10;
        static float Values[Header+Marks+1+FHFTraining::MaxEnemyShots*10];
        int P=0;
        #define ADD(Field) Values[P++]=static_cast<float>(Run.Field)
        ADD(Stage);ADD(Weapon);ADD(Optic);ADD(Suppressed);ADD(Hits);ADD(Goal);ADD(Shots);ADD(Rounds);
        ADD(Health);ADD(Wave);ADD(Prompt);ADD(Status);ADD(X);ADD(Y);ADD(Z);ADD(Eye);ADD(Seconds);
        ADD(ReloadLeft);ADD(HitLeft);ADD(Recoil);ADD(DamageLeft);ADD(Wind);ADD(Door[0]);ADD(Door[1]);
        ADD(Slide);ADD(Accuracy());ADD(Score());ADD(Medal());ADD(Capacity());ADD(Zoom());ADD(Count());ADD(Exploring);
        ADD(Kit);ADD(Armor);ADD(Meds);ADD(Slash);ADD(Heal);ADD(Strike);
        ADD(Grenades);ADD(Toss);ADD(Fuse);ADD(GrenadeX);ADD(GrenadeY);ADD(GrenadeZ);ADD(Blast);ADD(Bounce);
        #undef ADD
        for(int I=0;I<Run.Count();++I)
        {
            const FHFMark T=Run.Target(I);
            Values[P++]=T.X;Values[P++]=T.Y;Values[P++]=T.Z;
            Values[P++]=T.Scale;Values[P++]=T.Flash;Values[P++]=T.Alive;
            Values[P++]=float(T.Gun);Values[P++]=float(T.Ammo);
            Values[P++]=T.Muzzle;Values[P++]=T.Reload;
        }
        P=Header+Marks;
        Values[P++]=float(Run.EnemyCount);
        for (int I=0;I<Run.EnemyCount;++I)
        {
            const auto& S=Run.EnemyShots[I];
            Values[P++]=float(S.Bot);Values[P++]=float(S.Gun);Values[P++]=float(S.Loss);
            Values[P++]=S.X;Values[P++]=S.Y;Values[P++]=S.Z;
            Values[P++]=S.AimX;Values[P++]=S.AimY;Values[P++]=S.AimZ;
            Values[P++]=S.OnTarget;
        }
        return Values;
    }
}
