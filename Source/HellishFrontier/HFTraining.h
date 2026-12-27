#pragma once

// The same deterministic simulation runs on the UE game thread and in WASM.
// Distances are metres. X points to the right and Y down the course.
#if !defined(__wasm__)
#include <cmath>
#endif

struct FHFMark
{
    float X, Y, Z, Scale, Flash;
    bool Alive;
    int Gun=0, Ammo=0;
    float Muzzle=0, Reload=0;
};

// Arena coordinates in metres. The renderer tests the muzzle-to-aim segment
// against its actual mesh, then resolves the event exactly once per shot.
struct FHFEnemyShot
{
    int Bot, Gun, Loss;
    float X,Y,Z,AimX,AimY,AimZ;
    bool OnTarget, Resolved;
};

class FHFTraining
{
public:
    static constexpr float ReloadDuration=1.45f;
    static constexpr float AttachmentDuration=1.15f;
    static constexpr int Vest=1, Blade=2, Aid=4, Grenade=8, FullKit=Vest|Blade|Aid|Grenade;
    static constexpr int VestCapacity=50, Treatment=40;
    static constexpr float KnifeDuration=.55f, KnifeContact=.20f, KnifeReach=2.10f;
    static constexpr float HealDuration=1.20f;
    static constexpr float TossDuration=.70f, ReleaseTime=.32f, FuseDuration=1.65f;
    static constexpr float BlastDuration=1.15f, BlastRadius=4.f;
    int Kit=0, Armor=0, Meds=0, Grenades=0;
    float Toss=0, Fuse=0, GrenadeX=0, GrenadeY=0, GrenadeZ=0, Blast=0;
    bool Bounce=false;
    float Slash=0, Heal=0;
    bool Strike=false;
    int Stage=0, Weapon=0, Optic=0, Hits=0, Goal=6, Shots=0, Rounds=12;
    int Health=100, Wave=1, Prompt=0, Status=0;
    bool Suppressed=false, Exploring=false, Running=false;
    float X=0, Y=0, Z=0, Eye=1.64f, Seconds=0, ReloadLeft=0, HitLeft=0, Recoil=0;
    float DamageLeft=0, Wind=0, Door[2]{}, Slide=0, AttachmentLeft=0;

    static constexpr int Sectors=8,Plaza=7,Arsenal=6,Arena=5;
    static constexpr float OriginX(int Index)
    {
        constexpr float Xs[]={0,-74,-44,24,54,-20,-20,0};
        return Index>=0 && Index<Sectors ? Xs[Index] : 0;
    }
    static constexpr float OriginY(int Index) { return Index==Arena ? 8.f : 0.f; }
    static constexpr int MaxEnemyShots=12;
    int EnemyCount=0;
    FHFEnemyShot EnemyShots[MaxEnemyShots]{};

    // A new session can restore a saved kit. Once play starts the
    // combat loadout is locked until the player returns to the armory.
    bool SetKit(int Mask)
    {
        if (Mask<0 || Mask>FullKit || Busy() || (Stage==Arena && !LoadoutWindow)) return false;
        RestoreKit(Mask);
        LoadoutWindow=false;
        return true;
    }
    bool Knife()
    {
        if (!(Kit&Blade) || Status || Exploring || Stage==3 || Busy() || Cooldown>0) return false;
        Pending=Strike=LoadoutWindow=false;
        Running=true;
        Slash=KnifeDuration;
        return true;
    }
    bool Stab(int I,float Meters)
    {
        // Only the renderer knows the nearest unobstructed surface. A miss
        // or a contact outside blade reach still consumes this swing.
        if (!Strike) return false;
        Strike=false;
        if (!(Kit&Blade) || Status || !(Meters>0 && Meters<=KnifeReach) || !Target(I).Alive) return false;
        ApplyHit(I,2);
        return true;
    }
    bool StartHeal()
    {
        if (Stage!=Arena || !(Kit&Aid) || Meds<=0 || Health<=0 || Health>=100 ||
            Status || Exploring || Busy() || Cooldown>0) return false;
        Pending=Strike=LoadoutWindow=false;
        --Meds;
        Heal=HealDuration;
        return true;
    }
    bool ThrowGrenade(float Yaw,float Pitch)
    {
        if (Stage!=Arena || !(Kit&Grenade) || Grenades<=0 || Status || Exploring ||
            Hits>=Goal || Busy() || Cooldown>0 || !(Abs(Yaw)<=1e6f && Abs(Pitch)<=1.58f)) return false;
        Pending=Strike=LoadoutWindow=false;
        --Grenades;
        Toss=TossDuration;
        TossYaw=Yaw;
        TossPitch=Pitch;
        TossWave=Wave;
        return true;
    }
    void ResolveEnemy(int Index,bool Unobstructed)
    {
        if (Stage!=Arena || Status || VictoryPending || Index<0 || Index>=EnemyCount) return;
        auto& Shot=EnemyShots[Index];
        if (Shot.Resolved) return;
        Shot.Resolved=true;
        if (!Shot.OnTarget || !Unobstructed || BehindCover(Shot)) return;
        DamagePlayer(Shot.Loss);
    }
    void Continue()
    {
        if (Status==1) { Status=0; Running=false; Pending=false; }
    }

    int Threat() const
    {
        if (Stage!=Arena || Status || Hits>=Goal) return -1;
        for (int I=0;I<Count();++I)
            if (Locked[I] && !(Down & (1<<I))) return I;
        return -1;
    }
    int Capacity() const { return Weapon==1 ? 24 : Weapon==2 ? 6 : 12; }
    float Zoom() const
    {
        if (Exploring) return 2.8f;
        if (Weapon==1) return Optic ? 4.5f : 1.45f;
        return Weapon==2 ? Scopes.Marksman[Optic] : Scopes.Carbine[Optic];
    }
    void AdjustZoom(int Delta)
    {
        if (Status || Exploring || Stage==3 || Weapon==1 || Busy()) return;
        const float Value=Zoom()+.5f*float(Delta);
        if (Weapon==2) Scopes.Marksman[Optic]=Optic ? Clamp(Value,3,10) : Clamp(Value,2,6);
        else Scopes.Carbine[Optic]=Optic ? Clamp(Value,2,6) : Clamp(Value,1.5f,4);
    }
    void ToggleSuppressor()
    {
        if (Status || Exploring || Stage==3 || Busy()) return;
        LoadoutWindow=false;
        AttachmentLeft=AttachmentDuration;
        Pending=false;
    }
    float Drop(float Meters) const
    {
        float Time=Meters/(Weapon==2 ? 265.f : Weapon==1 ? 165.f : 210.f);
        if (Suppressed) Time*=1.05f;
        return Stage==4 ? 4.905f*Time*Time : 0;
    }
    float Drift(float Meters) const
    {
        return Stage==4 ? Wind*Drop(Meters)*.38f : 0;
    }
    int Count() const
    {
        constexpr int Sizes[]={6,4,4,0,3,3,3,0};
        return Exploring ? 0 : Stage==5 ? (Wave==1 ? 2 : 3) : Sizes[Stage];
    }
    int Accuracy() const { return Shots ? (100*Contacts+Shots/2)/Shots : 0; }
    int Score() const
    {
        if (Stage>=Arsenal || Exploring) return 0;
        const int Performance=Stage==3 ? 300 : Accuracy()*3;
        return 400*Hits/Goal+Performance+int(Clamp(300.f-150.f*Seconds/Par(),0,300));
    }
    int Medal() const
    {
        if (Status!=1) return 0;
        return Score()>=850 ? 3 : Score()>=700 ? 2 : 1;
    }
    void Begin(int Index)
    {
        const int Gun=Weapon, Sight=Optic, Mask=Kit;
        const bool Quiet=Suppressed;
        const auto Settings=Scopes;
        *this=FHFTraining{};
        Scopes=Settings;
        RestoreKit(Mask);
        Stage=Index>=0 && Index<Sectors ? Index : 0;
        Goal=Stage==5 ? 8 : Stage==3 ? 4 : Stage==6 ? 3 : Count();
        Equip(Gun,Sight,Quiet);
        if (Stage==4) Wind=3.4f;
        if (Stage==Arena) { NextWave(); Running=true; }
        if (Stage==Plaza) Y=-18;
    }
    void Equip(int Gun, int Sight, bool Quiet)
    {
        if (AttachmentLeft || Slash || Heal || Toss || VictoryPending) return;
        if (Gun!=Weapon)
        {
            Weapon=Gun>=0 && Gun<3 ? Gun : 0;
            Rounds=Capacity();
            ReloadLeft=0;
        }
        Optic=Sight ? 1 : 0;
        Suppressed=Quiet;
    }
    void Reload()
    {
        if (!Status && !Exploring && Stage!=3 && Rounds<Capacity() && !Busy())
            ReloadLeft=ReloadDuration;
    }
    bool Fire()
    {
        Pending=false;
        if (Status || Exploring || Stage==3 || Rounds<=0 || Busy() || Cooldown>0) return false;
        Strike=LoadoutWindow=false;
        Pending=Running=true;
        ++Shots;
        --Rounds;
        Recoil=1;
        Cooldown=Weapon==1 ? .081f : Weapon==2 ? .46f : .14f;
        return true;
    }
    void Hit(int I)
    {
        if (!Pending || Status || !Target(I).Alive) return;
        Pending=false;
        ++Contacts;
        ApplyHit(I,Weapon==2 ? 2 : 1);
    }
    FHFMark Target(int I) const
    {
        if (I<0 || I>=Count()) return {0,0,0,1,0,false};
        FHFMark T{0,0,1.5f,1,0,!(Down & (1<<I))};
        switch (Stage)
        {
        case 0:
        {
            static constexpr float Positions[][3]={
                {-2.81f,6.25f,1.28f},{2.93f,10,1.66f},{-.84f,15.92f,1.48f},
                {3.85f,20.75f,3.81f},{-3.52f,25.71f,2.07f},{.6f,32.92f,1.65f}};
            T.X=Positions[I][0];T.Y=Positions[I][1];T.Z=Positions[I][2];
            break;
        }
        case 1:
            T.X=(2.4f+.59f*I)*Sin(Motion*(.81f+.14f*I)+I*2.32f);
            T.Y=9.f+6*I;
            T.Z=1.12f+.51f*I;
            T.Scale=1.06f+.052f*I;
            break;
        case 2:
            T.X=(I<2 ? -3.f : 3.f)+(I%2 ? 1.1f : -1.1f);
            T.Y=11;
            T.Z=1.44f;
            break;
        case 4:
            T.X=(I-1)*4.35f;
            T.Y=40.f+I*30;
            T.Z=1.75f;
            T.Scale=1.28f+.28f*I;
            break;
        case 5:
            // Separate patrol lanes. All three are visible from the entry
            // while the player can flank them on either side of the yard.
            T.X=(I==0 ? -2.f : I==1 ? 2.f : 0.f)
                +(.59f+.17f*Wave)*Sin(Motion*(.74f+.21f*Wave+.08f*I))*(I==1 ? -1 : 1);
            T.Y=(I==2 ? 25.f : I==0 ? 11.f : 18.f)+.74f*Sin(Motion*(.62f+.12f*I));
            T.Z=0;
            T.Flash=Flash[I];
            T.Gun=I;T.Ammo=Ammo[I];T.Muzzle=Muzzle[I];T.Reload=Reloading[I];
            break;
        case 6:
            T.X=2.25f+1.15f*I;T.Y=5.4f;T.Z=1.6f;T.Scale=.59f;
            T.Flash=Flash[I];
            break;
        }
        return T;
    }

    void Use()
    {
        if (Status || Exploring) return;
        if (Stage==2)
        {
            int I=NearestDoor();
            if (I>=0) Open[I]=!Open[I];
        }
        if (Stage==3 && Y>=9.13f && Y<10.7f && !Climb && Hits==1)
        {
            Backwards=false;
            Climb=.78f;
            ClimbFrom=Y;
            Velocity=0;
        }
    }
    void Jump()
    {
        if (Status || VictoryPending || Slide || Climb || Z>.001f || Velocity>0) return;
        if (Stage==3 && Prompt==4) { Use();return; }
        Velocity=4.58f;
        if (!Exploring) Running=true;
    }
    void Duck()
    {
        if (Status || VictoryPending || Z>.001f || Climb || Slide) return;
        Slide=.91f;
        if (!Exploring) Running=true;
    }
    void Move(float Dt,float Lateral,float Forward,float Yaw,bool Sprint)
    {
        EnemyCount=0;
        Strike=Bounce=false;
        if (Dt<=0) return;
        LoadoutWindow=false;
        const float Length=Root(Lateral*Lateral+Forward*Forward);
        if (Status==1 && Forward*Sin(Yaw+1.57079633f)-Lateral*Sin(Yaw)<-.01f) Continue();
        if (Status) return;
        float Remaining=Clamp(Dt,0,.65f);
        if (Length>1) { Lateral/=Length;Forward/=Length; }
        float S=Sin(Yaw), C=Sin(Yaw+1.57079633f);
        if (!Exploring && Length>.01f) Running=true;
        while (Remaining>0 && !Status)
        {
            const float D=Clamp(Remaining,0,.016f);
            Remaining-=D;
            Step(D,Lateral*C+Forward*S,Forward*C-Lateral*S,Sprint);
        }
    }

private:
    bool LoadoutWindow=true;
    bool Busy() const { return ReloadLeft || AttachmentLeft || Slash || Heal || Toss || VictoryPending; }
    void RestoreKit(int Mask)
    {
        Kit=Mask;
        Armor=Kit&Vest ? VestCapacity : 0;
        Meds=Kit&Aid ? 1 : 0;
        Grenades=Kit&Grenade ? 1 : 0;
    }
    void DamagePlayer(int Loss)
    {
        if (Loss<=0) return;
        const int Absorbed=Loss<Armor ? Loss : Armor;
        Armor-=Absorbed;
        const int Wound=Loss-Absorbed;
        Health=Health>Wound ? Health-Wound : 0;
        DamageLeft=.36f;
        if (!Health)
        {
            Status=2;
            Slash=Heal=Toss=Fuse=0;
            Strike=Pending=Bounce=false;
        }
    }
    // Preserve ballistic accuracy. A knife contact can score a training
    // target but counts as neither a fired round nor a ballistic hit.
    void ApplyHit(int I,int Power)
    {
        HitLeft=.14f;
        if (Stage==6)
        {
            ++Hits;
            Flash[I]=.35f;
            return;
        }
        if (Stage==5)
        {
            Flash[I]=.19f;
            BotArmor[I]-=Power;
            if (BotArmor[I]>0) return;
        }
        Down|=1<<I;
        ++Hits;
        if (Hits>=Goal) { Status=1; Toss=Fuse=0; return; }
        if (Stage==5 && Down==(1<<Count())-1)
        {
            ++Wave;
            Health=int(Clamp(float(Health+22),0,100));
            NextWave();
        }
    }
    struct FScopeSettings
    {
        float Carbine[2]{2.f,4.5f};
        float Marksman[2]{4.f,7.f};
    };
    FScopeSettings Scopes;
    struct FBlock { float X,Y,W,D; };
    int Down=0, Contacts=0, BotArmor[3]{};
    bool Pending=false,Open[2]{};
    float Cooldown=0, Motion=0, Velocity=0, Climb=0, ClimbFrom=0;
    float Attack[3]{}, Flash[3]{}, AimX[3]{}, AimY[3]{};
    bool Locked[3]{}, Backwards=false;
    int Ammo[3]{}, Burst[3]{}, Fired[3]{};
    float AimZ[3]{},Muzzle[3]{},Reloading[3]{};
    struct FCover { FBlock Footprint; float Height; };
    inline static constexpr FCover Cover[]={
        {{-4.2f,6,2.4f,1},1.25f},{{4.2f,6,2.4f,1},1.25f},
        {{-5.4f,16,2.4f,1},1.9f},{{5.4f,16,2.4f,1},1.9f},
        {{-4.2f,25,2.4f,1},1.25f},{{4.2f,25,2.4f,1},1.25f}
    };

    float Par() const
    {
        constexpr float Times[]={17,18,35,9,27,30,1,1};
        return Times[Stage];
    }
    static float Abs(float V) { return V<0 ? -V : V; }
    static float Root(float V)
    {
#if defined(__wasm__)
        return __builtin_sqrtf(V);
#else
        return std::sqrt(V);
#endif
    }
    static float Clamp(float A,float Lo,float Hi) { return A<Lo ? Lo : A>Hi ? Hi : A; }
    static float Sin(float A)
    {
        constexpr float Pi=3.14159265f;
        A-=int(A/(2*Pi))*(2*Pi);
        if (A>Pi) A-=2*Pi;
        if (A<-Pi) A+=2*Pi;
        if (A>Pi*.5f) A=Pi-A;
        if (A<-Pi*.5f) A=-Pi-A;
        float U=A*A;
        return A*(1+U*(-.16666667f+U*(.00833333f+U*(-.00019841f+U*.000002756f))));
    }
    int NearestDoor() const
    {
        if (Abs(Y-6.f)>2.13f || Abs(Abs(X)-3.f)>1.48f) return -1;
        return X<0 ? 0 : 1;
    }
    // Fallback for tests and distance-culled arena meshes. Use the actual
    // trajectory height, so a low barricade protects a crouch but allows a
    // shot over the top toward an exposed shoulder.
    static bool Crosses(float A,float B,float Low,float High,float& Enter,float& Leave)
    {
        if (Abs(B-A)<.00001f) return A>=Low && A<=High;
        const float U=(Low-A)/(B-A), V=(High-A)/(B-A);
        const float Near=U<V ? U : V, Far=U>V ? U : V;
        if (Near>Enter) Enter=Near;
        if (Far<Leave) Leave=Far;
        return Enter<=Leave;
    }
    static bool BehindCover(const FHFEnemyShot& S)
    {
        for (const FCover& Piece : Cover)
        {
            const FBlock& F=Piece.Footprint;
            float In=0,Out=1;
            if (Crosses(S.X,S.AimX,F.X-F.W*.5f,F.X+F.W*.5f,In,Out)
                && Crosses(S.Y,S.AimY,F.Y-F.D*.5f,F.Y+F.D*.5f,In,Out)
                && Crosses(S.Z,S.AimZ,0,Piece.Height,In,Out)) return true;
        }
        return false;
    }
    bool VictoryPending=false;
    int TossWave=0;
    float TossYaw=0, TossPitch=0, TravelX=0, TravelY=0, TravelZ=0;
    static constexpr float GrenadeRadius=.052f;

    void ReleaseGrenade()
    {
        const float S=Sin(TossYaw), C=Sin(TossYaw+1.57079633f);
        GrenadeX=X+.13f*S+.10f*C;
        GrenadeY=Clamp(Y+.13f*C-.10f*S,GrenadeRadius,32-GrenadeRadius);
        GrenadeZ=Z+Eye-.10f;
        const float Elevation=Clamp(TossPitch+.35f,-1.56f,1.56f);
        const float Horizontal=10*Sin(Elevation+1.57079633f);
        TravelX=Horizontal*S;
        TravelY=Horizontal*C;
        TravelZ=10*Sin(Elevation);
        Fuse=FuseDuration;
    }

    // Advance one horizontal axis at a time so glancing impacts retain
    // their tangential velocity. The same six boxes also block blast rays.
    void AdvanceAxis(float D,bool Lateral)
    {
        float& A=Lateral ? GrenadeX : GrenadeY;
        float& Speed=Lateral ? TravelX : TravelY;
        const float B=Lateral ? GrenadeY : GrenadeX;
        float Next=A+D*Speed;
        const float Edge=Clamp(Next,Lateral ? -9+GrenadeRadius : GrenadeRadius,
            (Lateral ? 9 : 32)-GrenadeRadius);
        bool Block=Edge!=Next;
        Next=Edge;
        for (const FCover& Piece : Cover)
        {
            if (GrenadeZ>=Piece.Height+GrenadeRadius) continue;
            const auto& F=Piece.Footprint;
            const float Center=Lateral ? F.X : F.Y;
            const float Extent=(Lateral ? F.W : F.D)*.5f+GrenadeRadius;
            const float Other=Lateral ? F.Y : F.X;
            const float Half=(Lateral ? F.D : F.W)*.5f+GrenadeRadius;
            if (B<=Other-Half || B>=Other+Half) continue;
            if (Next>Center-Extent && Next<Center+Extent)
            {
                Next=Speed>0 ? Center-Extent : Center+Extent;
                Block=true;
            }
        }
        A=Next;
        if (!Block) return;
        if (Abs(Speed)>1.1f) Bounce=true;
        Speed*=-.4f;
    }
    void Flight(float D)
    {
        AdvanceAxis(D,true);
        AdvanceAxis(D,false);
        float Floor=GrenadeRadius;
        for (const FCover& Piece : Cover)
        {
            const auto& F=Piece.Footprint;
            if (Abs(GrenadeX-F.X)<F.W*.5f+GrenadeRadius &&
                Abs(GrenadeY-F.Y)<F.D*.5f+GrenadeRadius && GrenadeZ>=Piece.Height+GrenadeRadius)
                Floor=Piece.Height+GrenadeRadius;
        }
        GrenadeZ+=D*(TravelZ-4.905f*D);
        TravelZ-=9.81f*D;
        if (GrenadeZ>=Floor) return;
        GrenadeZ=Floor;
        const bool Impact=TravelZ< -1.1f;
        if (Impact) Bounce=true;
        TravelZ=Impact ? -TravelZ*.34f : 0;
        const float Friction=Impact ? .47f : 1-4*D;
        TravelX*=Friction;
        TravelY*=Friction;
    }

    float Exposure(float A,float B,float H) const
    {
        const float DX=A-GrenadeX, DY=B-GrenadeY, DZ=H-GrenadeZ;
        const float Distance=Root(DX*DX+DY*DY+DZ*DZ);
        if (Distance>=BlastRadius ||
            BehindCover({0,0,0,GrenadeX,GrenadeY,GrenadeZ,A,B,H,true,false})) return 0;
        return 1-Distance/BlastRadius;
    }
    void Detonate()
    {
        Fuse=0;
        Blast=BlastDuration;
        DamagePlayer(int(85*Exposure(X,Y,Z+.55f*Eye)+.5f));
        // A gun or knife can finish the wave during flight. Never apply
        // delayed damage to its replacements, even within this loop.
        for (int I=0;I<Count() && Wave==TossWave && !Status;++I)
        {
            const FHFMark T=Target(I);
            if (T.Alive && Exposure(T.X,T.Y,T.Z+.90f)>0) ApplyHit(I,2);
        }
        if (Status==1)
        {
            // Let the explosion play before either client opens results.
            Status=0;
            VictoryPending=true;
            EnemyCount=0;
        }
    }
    void AdvanceGrenade(float D)
    {
        Blast=Clamp(Blast-D,0,BlastDuration);
        if (Toss>0)
        {
            constexpr float Release=TossDuration-ReleaseTime;
            const float Before=Toss;
            Toss-=D;
            if (Before>Release && Toss<=Release+.00001f)
            {
                ReleaseGrenade();
                D=Clamp(Release-Toss,0,D);
                if (Toss>Release) Toss=Release;
            }
            if (Toss<=.00001f) Toss=0;
        }
        if (Fuse<=0) return;
        float FlightTime=D<Fuse ? D : Fuse;
        while (FlightTime>0)
        {
            const float Substep=FlightTime<.004f ? FlightTime : .004f;
            Flight(Substep);
            FlightTime-=Substep;
        }
        Fuse-=D;
        if (Fuse<=.00001f) Detonate();
    }
    static int Magazine(int I) { return I==0 ? 12 : I==1 ? 24 : 6; }

    void NextWave()
    {
        Down=0;
        for (int I=0;I<3;I++)
        {
            Attack[I]=3.69f-.44f*Wave+1.17f*I;
            BotArmor[I]=Wave<3 ? 1 : 2;
            Ammo[I]=Magazine(I);
            Burst[I]=Fired[I]=0;
            Flash[I]=Muzzle[I]=Reloading[I]=0;
            Locked[I]=false;
        }
    }
    void EnemyFire(int I)
    {
        const FHFMark T=Target(I);
        const float DX=X-T.X,DY=T.Y-Y;
        const float Distance=Root(DX*DX+DY*DY);
        const float S=Distance>.01f ? DX/Distance : 0;
        const float C=Distance>.01f ? DY/Distance : 1;
        constexpr float Lengths[]={.70f,.57f,.91f};
        const float Gun=Lengths[I];
        const float MX=T.X-.31f*C+Gun*S, MY=T.Y-.31f*S-Gun*C;
        // Aim is committed before the burst. Spread grows with distance;
        // the precision rifle is slow and accurate, the SMG scatters.
        const float Spread=(I==0 ? .017f : I==1 ? .024f : .006f)*Distance;
        const float Phase=Fired[I]*2.399963f+1.71f*I+Wave;
        const float Lateral=Spread*Sin(Phase);
        float AX=AimX[I]+C*Lateral;
        float AY=AimY[I]+S*Lateral;
        float AZ=AimZ[I]+Spread*.69f*Sin(Phase*1.31f);
        // Test where the actual ray crosses the moving player's body.
        // Advancing along the line of fire is not the same as sidestepping.
        const float RayX=AX-MX,RayY=AY-MY;
        const float U=Clamp(((X-MX)*RayX+(Y-MY)*RayY)/
            Clamp(RayX*RayX+RayY*RayY,.0001f,2048.f),0.f,128.f);
        const float OffX=X-(MX+U*RayX), OffY=Y-(MY+U*RayY);
        const float Height=1.4f+U*(AZ-1.4f);
        const bool Connect=U>0 && OffX*OffX+OffY*OffY<.33f*.33f && Height>=Z && Height<Z+Eye+.09f;
        if (Connect) { AX=MX+U*RayX;AY=MY+U*RayY;AZ=Height; }
        constexpr int Damage[]={14,8,36};
        if (EnemyCount<MaxEnemyShots)
            EnemyShots[EnemyCount++]={I,I,Damage[I],MX,MY,1.4f,AX,AY,AZ,Connect,false};
        Muzzle[I]=.065f;
        ++Fired[I];
        --Ammo[I];
        --Burst[I];
        if (!Ammo[I])
        {
            Reloading[I]=ReloadDuration;
            Burst[I]=0;
        }
        if (Burst[I]) Attack[I]+=I==1 ? .081f : .14f;
        else
        {
            Locked[I]=false;
            Attack[I]=(I==2 ? 4.42f : I==1 ? 2.94f : 2.72f)-.29f*Wave;
        }
    }
    void Combat(float D)
    {
        for (int I=0;I<Count();++I)
        {
            Muzzle[I]=Clamp(Muzzle[I]-D,0,1);
            if (Down & (1<<I)) continue;
            if (Reloading[I]>0)
            {
                Reloading[I]=Clamp(Reloading[I]-D,0,ReloadDuration);
                if (!Reloading[I]) Ammo[I]=Magazine(I);
                continue;
            }
            Attack[I]-=D;
            if (!Locked[I] && Attack[I]<(I==2 ? 1.48f : 1.22f)-.16f*Wave)
            {
                Locked[I]=true;
                AimX[I]=X;AimY[I]=Y;AimZ[I]=Z+Eye*.81f;
                Burst[I]=I==0 ? 2 : I==1 ? 4 : 1;
            }
            if (Attack[I]<=0) EnemyFire(I);
        }
    }

    // Crossing a threshold changes only local coordinates and trial state.
    // Never equip a fresh magazine or interrupt a reload mid-stride.
    void Enter(int Index,float WorldX,float WorldY)
    {
        const int Remaining=Rounds, HP=Health;
        const float Height=Z, Vertical=Velocity, Camera=Eye, Sliding=Slide;
        const float Refill=ReloadLeft, Thread=AttachmentLeft, Wait=Cooldown, Kick=Recoil;
        const float Swing=Slash;
        Begin(Index);
        LoadoutWindow=false;
        if (Index!=3) Slash=Swing;
        X=WorldX-OriginX(Index);Y=WorldY-OriginY(Index);
        Z=Height;Velocity=Vertical;Eye=Camera;Slide=Sliding;
        ReloadLeft=Refill;AttachmentLeft=Thread;Cooldown=Wait;Recoil=Kick;
        Rounds=Remaining;Health=Index>=Arsenal ? 100 : HP;
        Running=Index<Arsenal;
    }
    static int Entrance(float A)
    {
        for (int I=0;I<Plaza;++I)
        {
            if (I==Arena) continue;
            const float Half=I==0 ? 2.14f : I==3 ? 2.65f : 2.72f;
            if (Abs(A-OriginX(I))<Half) return I;
        }
        return -1;
    }
    static bool Touch(float A,float B,const FBlock& Wall)
    {
        return Abs(A-Wall.X)<.265f+Wall.W*.5f && Abs(B-Wall.Y)<.265f+Wall.D*.5f;
    }
    bool Blocked(float A,float B) const
    {
        if (Stage==1 || Stage==4)
            return Abs(A)>2.31f && B> -3.2f && B< -1.91f;
        if (Stage==2)
        {
            if (Abs(A)>2.78f && B> -2.91f && B< -1.8f) return true;
            if (Touch(Abs(A),B,{4.91f,-3.62f,.43f,.43f})) return true;
            constexpr FBlock Walls[]={
#include "HFObstacles.inl"
            };
            for (const FBlock& Wall : Walls) if (Touch(A,B,Wall)) return true;
            for (int I=0;I<2;++I)
            {
                const float Center=I ? 3.f : -3.f;
                if (Door[I]<.84f && Touch(A,B,{Center,6,1.6f,.26f})) return true;
                if (Door[I]>=.84f && Touch(A,B,{Center-.8f,6.8f,.12f,1.6f})) return true;
            }
        }
        if (Stage==Arsenal)
        {
            if (Touch(A,B,{-4,2.14f,4.42f,.9f})) return true;
            for (int I=0;I<3;++I)
            {
                const auto T=Target(I);
                if (Touch(A,B,{T.X,T.Y,.3f,.2f})) return true;
            }
        }
        if (Stage==Arena)
        {
            for (const auto& Piece : Cover) if (Touch(A,B,Piece.Footprint)) return true;
            for (int I=0;I<Count();++I)
            {
                const auto T=Target(I);
                if (T.Alive && Touch(A,B,{T.X,T.Y,.68f,.56f})) return true;
            }
        }
        if (Stage==0)
        {
            if (Touch(Abs(A),B,{2.87f,-4.875f,.19f,2.29f})) return true;
            if (Touch(A,B,{-3.34f,10.8f,2.24f,4.76f})) return true;
            constexpr FBlock Props[]={
#include "HFProps.inl"
            };
            for (const FBlock& Prop:Props) if (Touch(A,B,Prop)) return true;
            if (!Exploring)
            {
                for(int I=0;I<6;++I)
                {
                    auto T=Target(I);
                    if (T.Alive && Touch(A,B,{T.X,T.Y,.38f,.26f})) return true;
                }
            }
        }
        return false;
    }

    void Step(float D,float DX,float DY,bool Sprint)
    {
        Pending=false;
        if (VictoryPending)
        {
            Blast-=D;
            if (Blast<=.30f) { VictoryPending=false; Status=1; Blast=0; }
            return;
        }
        if (Running && (Hits<Goal || Stage==Arsenal)) Seconds+=D;
        Motion+=D;
        if (Stage==4) Wind=3.2f+1.1f*Sin(Motion*.32f);
        Cooldown=Clamp(Cooldown-D,0,1);
        HitLeft=Clamp(HitLeft-D,0,1);
        Recoil*=1-14*D;
        DamageLeft=Clamp(DamageLeft-D,0,1);
        if (Slash>0)
        {
            constexpr float Contact=KnifeDuration-KnifeContact;
            const float Before=Slash;
            Slash-=D;
            if (Before>Contact && Slash<=Contact+.00001f)
            {
                // Latch until the end of Move, not just this substep.
                Strike=true;
                if (Slash>Contact) Slash=Contact;
            }
            if (Slash<=.00001f) Slash=0;
        }
        if (Heal>0)
        {
            Heal-=D;
            if (Heal<=.00001f)
            {
                Heal=0;
                Health=Health+Treatment>100 ? 100 : Health+Treatment;
            }
        }
        if (AttachmentLeft>0)
        {
            AttachmentLeft-=D;
            // Avoid carrying a sub-millisecond rounding residue for another frame.
            if (AttachmentLeft<=.00001f) { AttachmentLeft=0; Suppressed=!Suppressed; }
        }
        if (ReloadLeft>0)
        {
            ReloadLeft-=D;
            if (ReloadLeft<=.00001f) { ReloadLeft=0; Rounds=Capacity(); }
        }
        for (float& F:Flash) F=Clamp(F-D,0,1);
        Prompt=Stage==Arsenal && X<-1.f && Y>.22f && Y<4.f ? 6 : 0;
        if (Stage==2)
        {
            for (int I=0;I<2;++I)
            {
                if (Door[I]>.84f && Abs(X-(I ? 3.f : -3.f))<1.05f && Y>5.56f && Y<6.5f) Open[I]=true;
                Door[I]=Clamp(Door[I]+D*(Open[I] ? 2.1f : -2.1f),0,1);
            }
            int Index=NearestDoor();
            if (Index>=0) Prompt=Open[Index] ? 2 : 1;
        }
        if (Climb>0)
        {
            Climb=Clamp(Climb-D,0,.78f);
            const float F=1-Climb/.78f;
            Z=1.7f*Clamp(F*3,0,1);
            const float Landing=Backwards ? 9.83f : 12.2f;
            Y=ClimbFrom+(Landing-ClimbFrom)*Clamp((F-.3f)/.7f,0,1);
            if (!Climb && Hits<Goal) Hits=Backwards ? 1 : 2;
            return;
        }
        Velocity-=9.81f*D;
        Z+=D*Velocity;
        if (Z<=0) Z=Velocity=0;
        Slide=Clamp(Slide-D,0,1);
        const bool Track=Stage==3;
        if (Track && Slide) { DX=0;DY=DY<0 ? -1.f : 1.f; }
        const float Speed=Slide ? 6.7f : Sprint ? 6.35f : 3.95f;
        const float CandidateX=X+DX*D*Speed, CandidateY=Y+DY*D*Speed;
        if (Stage==Plaza)
        {
            // The south gate of the village projects farther into the
            // promenade than the other portals. Leave room for the player.
            Eye=Slide ? .79f : Clamp(Eye+5*D,.79f,1.64f);
            const float A=Clamp(CandidateX,-80,60);
            if (Y<=(Abs(A)<11.3f ? -7.42f : -6.29f) || Entrance(A)>=0) X=A;
            const int Index=Entrance(X);
            const float Edge=Abs(X)<11.3f ? -7.42f : -6.29f;
            if (CandidateY> -6 && Index>=0) Enter(Index,X,CandidateY);
            else Y=Clamp(CandidateY,-20,Index<0 ? Edge : -6.f);
            return;
        }
        constexpr float Bounds[][3]={
            {4.56f,-6,33.82f},{3,-6,2.5f},{6.8f,-6,13.6f},{2.8f,-6,26},
            {3,-6,2.5f},{8.68f,0,31.65f},{5.65f,-6,8}
        };
        const auto& Limit=Bounds[Stage];
        float NX=Clamp(CandidateX,-Limit[0],Limit[0]);
        if (Y< -5.66f && Entrance(NX+OriginX(Stage))!=Stage) NX=X;
        if (((Stage==Arsenal && Y>7.29f) || (Stage==Arena && Y<.34f)) && Abs(NX)>2.72f) NX=X;
        if (!Blocked(NX,Y)) X=NX;
        if (CandidateY<Limit[1])
        {
            if (Stage==Arena && Abs(X)<=2.72f) { Enter(Arsenal,X+OriginX(Arena),CandidateY+8);return; }
            if (Stage!=Arena && Entrance(X+OriginX(Stage))==Stage)
            { Enter(Plaza,X+OriginX(Stage),CandidateY);return; }
        }
        if (Stage==Arsenal && CandidateY>8 && Abs(X)<=2.72f)
        { Enter(Arena,X+OriginX(Arsenal),CandidateY);return; }
        float NY=Clamp(CandidateY,Limit[1],Limit[2]);
        if (Stage!=Arena && Entrance(X+OriginX(Stage))!=Stage && NY< -5.66f) NY=-5.66f;
        if (Stage==Arsenal && Abs(X)>2.72f && NY>7.29f) NY=7.29f;
        if (Stage==Arena && Abs(X)>2.72f && NY<.34f) NY=.34f;
        if (Track)
        {
            if (NY>=4.54f && NY<=5.46f)
            {
                if (Z<.69f && Y<4.54f) NY=4.53f;
                else if (Z<.69f) {Z=.69f;Velocity=0;}
            }
            if (Hits==0 && NY>5.46f) Hits=1;
            if (Y<=10.31f && NY>10.31f)
            {
                NY=10.31f;
                if (Hits>=Goal) { Backwards=false;Climb=.78f;ClimbFrom=Y;Velocity=0; }
            }
            if (Y>=11.69f && NY<11.69f)
            {
                NY=11.69f;
                Backwards=true;Climb=.78f;ClimbFrom=Y;Velocity=0;
            }
            if (NY>16.71f && NY<19.69f && !Slide)
            {
                if (Y<=16.71f) NY=16.71f;
                else if (Y>=19.69f) Slide=.91f;
                else Slide=.1f;
            }
            if (Hits==2 && NY>=19.69f) Hits=3;
            if (!Hits && NY>=1.8f) Prompt=3;
            if (Hits==1 && NY>=9.13f) Prompt=4;
            // The player can still be descending from the wall at this point.
            // Only ask for the slide when Duck() can actually start it.
            if (Hits==2 && NY>=14.1f && !Slide && Z<=.001f) Prompt=5;
            if (Hits==3 && NY>=24) { Hits=4; Status=1; }
        }
        Eye=Slide ? .79f : Clamp(Eye+5*D,.79f,1.64f);
        if (!Blocked(X,NY)) Y=NY;
        if (Stage==Arena)
        {
            AdvanceGrenade(D);
            if (!Status && Running && Hits<Goal) Combat(D);
        }
    }
};
