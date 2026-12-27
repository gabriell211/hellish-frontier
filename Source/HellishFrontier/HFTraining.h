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
};

class FHFTraining
{
public:
    static constexpr float ReloadDuration=1.45f;
    static constexpr float AttachmentDuration=1.15f;
    int Stage=0, Weapon=0, Optic=0, Hits=0, Goal=6, Shots=0, Rounds=12;
    int Health=100, Wave=1, Prompt=0, Status=0;
    bool Suppressed=false, Exploring=false, Running=false;
    float X=0, Y=0, Z=0, Eye=1.64f, Seconds=0, ReloadLeft=0, HitLeft=0, Recoil=0;
    float DamageLeft=0, Wind=0, Door[2]{}, Slide=0, AttachmentLeft=0;

    int Threat() const
    {
        if (Stage!=5 || Status) return -1;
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
        if (Status || Exploring || Stage==3 || Weapon==1 || ReloadLeft || AttachmentLeft) return;
        const float Value=Zoom()+.5f*float(Delta);
        if (Weapon==2) Scopes.Marksman[Optic]=Optic ? Clamp(Value,3,10) : Clamp(Value,2,6);
        else Scopes.Carbine[Optic]=Optic ? Clamp(Value,2,6) : Clamp(Value,1.5f,4);
    }
    void ToggleSuppressor()
    {
        if (Status || Exploring || Stage==3 || ReloadLeft || AttachmentLeft) return;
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
        constexpr int Sizes[]={6,4,4,0,3,3,3};
        return Exploring ? 0 : Stage==5 ? (Wave==1 ? 2 : 3) : Sizes[Stage];
    }
    int Accuracy() const { return Shots ? (100*Contacts+Shots/2)/Shots : 0; }
    int Score() const
    {
        if (Stage==6 || Exploring) return 0;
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
        const int Gun=Weapon, Sight=Optic;
        const bool Quiet=Suppressed;
        const auto Settings=Scopes;
        *this=FHFTraining{};
        Scopes=Settings;
        Stage=Index>=0 && Index<=6 ? Index : 0;
        Goal=Stage==5 ? 8 : Stage==3 ? 4 : Stage==6 ? 3 : Count();
        Equip(Gun,Sight,Quiet);
        if (Stage==4) Wind=3.4f;
        if (Stage==5) NextWave();
    }
    void Equip(int Gun, int Sight, bool Quiet)
    {
        if (AttachmentLeft) return;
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
        if (!Status && !Exploring && Stage!=3 && Rounds<Capacity() && !ReloadLeft && !AttachmentLeft)
            ReloadLeft=ReloadDuration;
    }
    bool Fire()
    {
        Pending=false;
        if (Status || Exploring || Stage==3 || Rounds<=0 || ReloadLeft>0 || AttachmentLeft>0 || Cooldown>0) return false;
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
        HitLeft=.14f;
        ++Contacts;
        if (Stage==6)
        {
            ++Hits;
            Flash[I]=.35f;
            return;
        }
        if (Stage==5)
        {
            Flash[I]=.19f;
            Armor[I]-=Weapon==2 ? 2 : 1;
            if (Armor[I]>0) return;
        }
        Down|=1<<I;
        ++Hits;
        if (Hits>=Goal) { Status=1; return; }
        if (Stage==5 && Down==(1<<Count())-1)
        {
            ++Wave;
            Health=int(Clamp(float(Health+22),0,100));
            NextWave();
        }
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
            T.X=(I==0 ? -1.46f : I==1 ? 1.44f : 0.f)
                 +(.31f+.173f*Wave)*Sin(Motion*(.72f+.415f*Wave)+I*2.35f);
            T.Y=I==2 ? 9.8f : I==0 ? 6.28f : 7.91f;
            T.Z=0;
            T.Flash=Flash[I];
            break;
        case 6:
            T.X=(I-1)*1.45f;T.Y=4.85f;T.Z=1.6f;T.Scale=.59f;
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
            Climb=.78f;
            ClimbFrom=Y;
            Velocity=0;
        }
    }
    void Jump()
    {
        if (Status || Slide || Climb || Z>.001f || Velocity>0) return;
        if (Stage==3 && Prompt==4) { Use();return; }
        Velocity=4.58f;
        if (!Exploring) Running=true;
    }
    void Duck()
    {
        if (Status || Z>.001f || Climb || Slide) return;
        Slide=.91f;
        if (!Exploring) Running=true;
    }
    void Move(float Dt,float Lateral,float Forward,float Yaw,bool Sprint)
    {
        if (Status || Dt<=0) return;
        float Remaining=Clamp(Dt,0,.65f);
        const float Length=Root(Lateral*Lateral+Forward*Forward);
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
    struct FScopeSettings
    {
        float Carbine[2]{2.f,4.5f};
        float Marksman[2]{4.f,7.f};
    };
    FScopeSettings Scopes;
    struct FBlock { float X,Y,W,D; };
    int Down=0, Contacts=0, Armor[3]{};
    bool Pending=false,Open[2]{};
    float Cooldown=0, Motion=0, Velocity=0, Climb=0, ClimbFrom=0;
    float Attack[3]{}, Flash[3]{}, AimX[3]{}, AimY[3]{};
    bool Locked[3]{};

    float Par() const
    {
        constexpr float Times[]={17,18,35,9,27,30,1};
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
    void NextWave()
    {
        Down=0;
        for (int I=0;I<3;I++)
        {
            Attack[I]=5.9f-.67f*Wave+1.52f*I;
            Armor[I]=Wave<3 ? 1 : 2;
            Flash[I]=0;
            Locked[I]=false;
        }
    }
    static bool Touch(float A,float B,const FBlock& Wall)
    {
        return Abs(A-Wall.X)<.265f+Wall.W*.5f && Abs(B-Wall.Y)<.265f+Wall.D*.5f;
    }
    bool Blocked(float A,float B) const
    {
        if (Stage==2)
        {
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
        if (Stage==0 || Stage==5)
        {
            if (Touch(A,B,{-3.34f,10.8f,2.24f,4.76f})) return true;
            constexpr FBlock Props[]={
#include "HFProps.inl"
            };
            for (const FBlock& Prop:Props) if (Touch(A,B,Prop)) return true;
            if (!Exploring && Stage==0)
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
        if (Running) Seconds+=D;
        Motion+=D;
        if (Stage==4) Wind=3.2f+1.1f*Sin(Motion*.32f);
        Cooldown=Clamp(Cooldown-D,0,1);
        HitLeft=Clamp(HitLeft-D,0,1);
        Recoil*=1-14*D;
        DamageLeft=Clamp(DamageLeft-D,0,1);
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
        if (Stage==5 && Running)
        {
            for (int I=0;I<Count();I++)
            {
                if (Down & (1<<I)) continue;
                Attack[I]-=D;
                // Each robot commits to the player's last location. Later
                // waves track longer, giving a shorter window to dodge.
                if (!Locked[I] && Attack[I] < 1.31f-.18f*Wave)
                {
                    Locked[I]=true;
                    AimX[I]=X;
                    AimY[I]=Y;
                }
                if (Attack[I]<=0)
                {
                    Attack[I]=6.5f-Wave*.92f+I*.35f;
                    Flash[I]=.21f;
                    Locked[I]=false;
                    const float OffX=X-AimX[I], OffY=Y-AimY[I];
                    if (OffX*OffX+OffY*OffY>.54f || Slide>0) continue;
                    const int Loss=5+Wave*2;
                    Health=Health>Loss ? Health-Loss : 0;
                    DamageLeft=.36f;
                    if (!Health) { Status=2;return; }
                }
            }
        }
        for (float& F:Flash) F=Clamp(F-D,0,1);
        Prompt=0;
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
            Y=ClimbFrom+(12.2f-ClimbFrom)*Clamp((F-.3f)/.7f,0,1);
            if (!Climb) Hits=2;
            return;
        }
        Velocity-=9.81f*D;
        Z+=D*Velocity;
        if (Z<=0) Z=Velocity=0;
        Slide=Clamp(Slide-D,0,1);
        const bool Track=Stage==3;
        if (Track && Slide) { DX=0;DY=1; }
        const float Speed=Slide ? 6.7f : Sprint ? 6.35f : 3.95f;
        constexpr float Bounds[][3]={
            {4.56f,-5.25f,33.82f},{3,-1,2.5f},{6.8f,-2,13.6f},{2.8f,-2,26},
            {3,-1,2.5f},{4.1f,-1.8f,3.2f},{2.5f,-1,1}
        };
        const auto& Limit=Bounds[Stage];
        float NX=Clamp(X+DX*D*Speed,-Limit[0],Limit[0]);
        float NY=Clamp(Y+DY*D*Speed,Limit[1],Limit[2]);
        if (Track)
        {
            if (NY>=4.54f && NY<=5.46f)
            {
                if (Z<.69f && Y<4.54f) NY=4.53f;
                else if (Z<.69f) {Z=.69f;Velocity=0;}
            }
            if (Hits==0 && NY>5.46f) Hits=1;
            if (Hits<2 && NY>10.31f) NY=10.31f;
            if (Hits>=2 && NY<11.69f) NY=11.69f;
            if (NY>16.71f && NY<19.69f && !Slide)
            {
                if (Y<=16.71f) NY=16.71f;
                else if (Y>=19.69f) NY=19.69f;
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
        if (!Blocked(NX,Y)) X=NX;
        if (!Blocked(X,NY)) Y=NY;
    }
};
