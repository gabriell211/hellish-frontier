#include <initializer_list>
#include "../Source/HellishFrontier/HFTraining.h"
#include <cassert>
#include <cstdio>

static void TestZoom()
{
    FHFTraining T;
    struct Scope { int Gun,Sight; float Default,Min,Max; };
    for (auto S : {Scope{0,0,2,1.5f,4},Scope{0,1,4.5f,2,6},Scope{2,0,4,2,6},Scope{2,1,7,3,10}})
    {
        T.Equip(S.Gun,S.Sight,false);
        assert(T.Zoom()==S.Default);
        T.AdjustZoom(1); assert(T.Zoom()==S.Default+.5f);
        T.AdjustZoom(-100); assert(T.Zoom()==S.Min);
        T.AdjustZoom(100); assert(T.Zoom()==S.Max);
    }
    for (int Sight : {0,1})
    {
        T.Equip(1,Sight,false);
        T.AdjustZoom(5);
        assert(T.Zoom()==(Sight ? 4.5f : 1.45f));
    }
    T.Begin(4);
    T.Equip(0,0,true); assert(T.Zoom()==4);
    T.Equip(2,1,false); assert(T.Zoom()==10);
    T.Equip(0,1,false); assert(T.Zoom()==6);
    T.AdjustZoom(-2);
    T.Equip(2,0,false); assert(T.Zoom()==6);
    T.Begin(0);
    T.Exploring=true; T.AdjustZoom(-3); assert(T.Zoom()==2.8f);
    T.Begin(0); assert(T.Zoom()==6);
    T.Equip(0,1,false); assert(T.Zoom()==5);
}

static void TestHandling()
{
    for (int Gun : {0,1,2})
    {
        FHFTraining T;
        T.Equip(Gun,0,false);
        const float Zoom=T.Zoom();
        assert(T.Fire());
        T.ToggleSuppressor();
        assert(T.AttachmentLeft==1.15f);
        T.Move(.6f,0,0,0,false);
        T.ToggleSuppressor(); T.Reload(); T.AdjustZoom(1); T.Equip((Gun+1)%3,1,true);
        assert(!T.Fire() && !T.Suppressed && T.Weapon==Gun && !T.Optic && !T.ReloadLeft && T.Zoom()==Zoom);
        T.Move(.55f,0,0,0,false);
        assert(T.Suppressed && !T.AttachmentLeft);
        T.Reload();
        assert(T.ReloadLeft==1.45f);
        T.ToggleSuppressor();
        assert(!T.AttachmentLeft);
        T.Move(.6f,0,0,0,false); T.Move(.6f,0,0,0,false);
        assert(T.Rounds==T.Capacity()-1 && !T.Fire());
        T.Move(.25f,0,0,0,false);
        assert(!T.ReloadLeft && T.Rounds==T.Capacity());
        T.ToggleSuppressor();
        T.Move(.3f,0,0,0,false);
        T.Begin(4); // Cancelling leaves the last fully seated attachment in place.
        assert(T.Suppressed && !T.AttachmentLeft);
        T.ToggleSuppressor();
        T.Move(.5f,0,0,0,false); T.Move(.65f,0,0,0,false);
        assert(!T.Suppressed && !T.AttachmentLeft && T.Fire());
        T.Begin(6);assert(T.Fire());
        T.Equip(Gun,1,false);assert(T.Rounds==T.Capacity()-1);
        T.Reload(); T.Equip((Gun+1)%3,1,false);
        assert(!T.ReloadLeft && T.Rounds==T.Capacity());
        T.Begin(3); T.ToggleSuppressor(); assert(!T.AttachmentLeft);
        T.Begin(0); T.Exploring=true; T.ToggleSuppressor(); assert(!T.AttachmentLeft);
    }
}


static void Walk(FHFTraining& T,float Metres,float Lateral,float Forward)
{
    // Use frame-sized increments, including transitions in the middle of a
    // frame. World positions should never jump as a sector changes.
    for (float Left=Metres;Left>.00001f;)
    {
        const float Step=Left>.15f ? .15f : Left;
        const float X=T.X+T.OriginX(T.Stage), Y=T.Y+T.OriginY(T.Stage);
        T.Move(Step/3.95f,Lateral,Forward,0,false);
        assert(std::abs(T.X+T.OriginX(T.Stage)-X)<Step*1.72f+.001f);
        assert(std::abs(T.Y+T.OriginY(T.Stage)-Y)<Step*1.72f+.001f);
        Left-=Step;
    }
}

static void TestCampus()
{
    FHFTraining T;
    T.Begin(0);T.Exploring=true;
    Walk(T,4,0,-1);
    assert(T.Stage==0 && T.Exploring);
    Walk(T,6,0,-1);
    assert(T.Stage==7 && !T.Exploring && !T.Count() && !T.Score());
    T.Equip(1,1,true);
    assert(T.Fire() && T.Rounds==23);
    float Last=0;
    for (int I : {1,2,6,0,3,4})
    {
        const float DX=T.OriginX(I)-Last;
        Walk(T,std::abs(DX),DX<0?-1:1,0);
        Walk(T,10,0,1);
        assert(T.Stage==I && std::abs(T.X)<.01f && std::abs(T.Y)<.01f);
        assert(T.Weapon==1 && T.Optic==1 && T.Suppressed && T.Rounds==23);
        Walk(T,10,0,-1);
        assert(T.Stage==7 && std::abs(T.Y+10)<.01f);
        Last=T.OriginX(I);
    }
    T.Begin(7);
    assert(T.X==0 && T.Y==-18);
    Walk(T,11,1,0);Walk(T,18,0,1);
    assert(T.Stage==7 && T.Y<=-6); // A street wall is not a gate.
    T.Begin(6);
    Walk(T,3,-1,0);Walk(T,2,0,1);
    assert(T.Prompt==6 && T.Y<1.5f);
    Walk(T,3,1,0);
    Walk(T,7.5f-T.Y,0,1);
    assert(T.Stage==6 && T.Prompt==0);
    T.Equip(2,1,true);T.AdjustZoom(2);assert(T.Fire());
    T.Equip(2,0,true);T.Equip(2,1,true);
    assert(T.Rounds==5 && T.Zoom()==8);
    T.Reload();
    Walk(T,.7f,0,1);
    assert(T.Stage==5 && T.Suppressed && T.Zoom()==8 && T.Rounds==5);
    assert(T.ReloadLeft>1 && T.ReloadLeft<T.ReloadDuration);
    T.Move(.65f,0,0,0,false);T.Move(.65f,0,0,0,false);
    assert(T.Rounds==6 && T.Optic==1 && T.Weapon==2 && !T.ReloadLeft);
    T.Health=31;
    Walk(T,2.f,0,-1);
    assert(T.Stage==6 && T.Health==100 && T.Rounds==6);
    T.Begin(5);Walk(T,1,0,1);Walk(T,4.2f,1,0);Walk(T,8,0,1);
    assert(T.Y>5 && T.Y<5.5f); // Near sandbags are solid.
}

static void Resolve(FHFTraining& T,bool Visible)
{
    for (int I=0;I<T.EnemyCount;I++)
    {
        T.ResolveEnemy(I,Visible);
        const int Once=T.Health;
        T.ResolveEnemy(I,true);
        assert(T.Health==Once);
    }
}

static void TestCombat()
{
    FHFTraining T;
    T.Begin(5);
    T.Move(.4f,1,0,0,false);
    for(int I=0;I<45 && T.Threat()<0; ++I) T.Move(.1f,0,0,0,false);
    assert(T.Threat()==0);
    // The first burst is committed to the old position. Sidestep it.
    T.Move(.5f,-1,0,0,false);Resolve(T,true);
    T.Move(.5f,0,0,0,false);Resolve(T,true);
    T.Move(.38f,0,0,0,false);Resolve(T,true);
    assert(T.Health==100);
    // Standing still in the open, on the other hand, is lethal.
    for(int N=0;N<140 && !T.Status;N++)
    {
        T.Move(.6f,0,0,0,false);
        Resolve(T,true);
    }
    assert(T.Status==2 && T.Health==0);
    T.Begin(5);
    // Verify a physical block prevents otherwise lethal hits.
    for(int N=0;N<140;N++)
    {
        T.Move(.35f,0,0,0,false);
        Resolve(T,false);
    }
    assert(T.Health==100);
    // Test the built-in cover query independently of the render callback.
    T.EnemyCount=1;
    T.EnemyShots[0]={2,2,36,0,25,1.4f,5.4f,15.1f,1.35f,true,false};
    Resolve(T,true);
    assert(T.Health==100);
    T.EnemyShots[0]={2,2,36,0,25,1.4f,0,15.1f,1.35f,true,false};
    Resolve(T,true);
    assert(T.Health==64);

    T.Begin(5);
    assert(T.Fire());T.Hit(0);T.Move(.2f,0,0,0,false);
    assert(T.Fire());T.Hit(1);
    assert(T.Wave==2 && T.Count()==3);
    int Events[3]{}, Reloads[3]{}, Previous[3]{12,24,6};
    for(int N=0;N<850;N++)
    {
        T.Move(.05f,0,0,0,false);
        for (int I=0;I<T.EnemyCount;I++)
        {
            const auto& Shot=T.EnemyShots[I];
            assert(Shot.Gun==Shot.Bot && Shot.Gun>=0 && Shot.Gun<3);
            assert(Shot.Z==1.4f && Shot.Loss>0 && Shot.Loss<100);
            assert(!Shot.Resolved);
            ++Events[Shot.Gun];
        }
        for(int I=0;I<3;I++)
        {
            const auto M=T.Target(I);
            assert(M.Gun==I && M.Ammo>=0);
            if (M.Ammo>Previous[I]) { assert(!Previous[I]);++Reloads[I]; }
            if (!M.Ammo)assert(M.Reload>0);
            Previous[I]=M.Ammo;
        }
        Resolve(T,false);
    }
    for(int I=0;I<3;I++)assert(Events[I]>0 && Reloads[I]>0);
    assert(Events[1]>Events[0] && Events[0]>Events[2]);
}

static void TestKit()
{
    FHFTraining T;
    assert(!T.Knife() && !T.StartHeal());
    assert(!T.SetKit(-1) && !T.SetKit(16));
    for (int Mask=0;Mask<=15;++Mask)
    {
        T.Begin(6);
        assert(T.SetKit(Mask));
        assert(T.Kit==Mask && T.Armor==((Mask&1)?50:0) && T.Meds==((Mask&4)?1:0));
        assert(T.Grenades==((Mask&8)?1:0));
        assert(T.Knife()==bool(Mask&2));
    }

    // Reusable armory plate. Close combat never changes gun accuracy or ammo.
    T.Begin(6);
    assert(T.Kit==15 && T.Armor==50 && T.Meds==1 && T.Grenades==1);
    Walk(T,4,0,1);Walk(T,2.25f,1,0);
    assert(T.Fire());T.Hit(0);
    assert(!T.Knife());
    T.Move(.15f,0,0,0,false);
    assert(T.Fire());
    T.Move(.15f,0,0,0,false);
    assert(T.Accuracy()==50 && T.Rounds==10);
    assert(T.Knife() && !T.Fire() && !T.Knife() && !T.SetKit(0));
    T.Equip(2,1,true);T.ToggleSuppressor();T.Reload();
    assert(T.Weapon==0 && !T.AttachmentLeft && !T.ReloadLeft);
    T.Move(.19f,0,0,0,false);
    assert(!T.Strike && !T.Stab(0,1.4f));
    T.Move(.01f,0,0,0,false);
    assert(T.Strike && T.Stab(0,1.4f) && !T.Strike && !T.Stab(0,1.4f));
    assert(T.Hits==2 && T.Target(0).Alive && T.Accuracy()==50 && T.Shots==2 && T.Rounds==10);
    T.Move(.35f,0,0,0,false);
    assert(!T.Slash && T.Knife());
    T.Move(.24f,0,0,0,false);
    assert(T.Strike && !T.Stab(0,2.11f) && !T.Stab(0,1.f));
    T.Move(.35f,0,0,0,false);
    assert(T.Knife());
    T.Move(.21f,0,0,0,false);
    assert(T.Strike && !T.Stab(-1,.33f)); // first contact is cover
    T.Move(.4f,0,0,0,false);
    assert(T.Hits==2 && T.Knife());
    T.Move(.20f,0,0,0,false);
    assert(T.Strike);
    T.Move(.01f,0,0,0,false);
    assert(!T.Strike && !T.Stab(0,.3f));
    T.Move(.5f,0,0,0,false);
    T.Reload();assert(!T.Knife());
    T.Begin(3);assert(!T.Knife());
    T.Begin(0);T.Exploring=true;assert(!T.Knife());

    // Armor absorbs the first 50 points across hits. Blocked shots count
    // for neither armor nor health. The remaining damage carries through.
    T.Begin(5);assert(T.SetKit(7) && !T.StartHeal());
    auto Damage=[&](int Amount,bool Clear=true)
    {
        T.EnemyCount=1;
        T.EnemyShots[0]={0,0,Amount,0,11,1.4f,0,0,1.35f,true,false};
        Resolve(T,Clear);
    };
    Damage(36,false);assert(T.Armor==50 && T.Health==100);
    Damage(36);assert(T.Armor==14 && T.Health==100 && !T.StartHeal());
    Damage(36);assert(T.Armor==0 && T.Health==78 && !T.SetKit(7));
    assert(T.StartHeal() && !T.Meds && !T.Fire() && !T.Knife() && !T.StartHeal());
    T.ToggleSuppressor();T.Equip(1,1,false);
    assert(T.Weapon==0 && !T.AttachmentLeft);
    T.Move(.60f,0,0,0,false);
    assert(T.Health==78 && T.Heal>0);
    T.Move(.60f,0,0,0,false);
    assert(!T.Heal && T.Health==100 && !T.Meds && !T.Armor);
    Damage(11);assert(!T.StartHeal() && T.Health==89);
    Walk(T,1,0,-1);
    assert(T.Stage==6 && T.Kit==7 && T.Armor==50 && T.Meds==1 && T.Health==100);
    assert(T.SetKit(6) && !T.Armor);
    Walk(T,2,0,1);
    assert(T.Stage==5 && !T.SetKit(7) && T.Kit==6);
    Damage(58);assert(T.Health==42);
    assert(T.StartHeal());
    T.Move(.6f,0,0,0,false);T.Move(.6f,0,0,0,false);
    assert(T.Health==82 && T.Meds==0 && !T.Heal);
    T.Begin(5);assert(T.Health==100 && !T.Armor && T.Meds==1);
    T.Move(.02f,0,0,0,false);assert(!T.SetKit(7));
    Damage(67);assert(T.StartHeal());
    Damage(70);assert(!T.Heal && T.Status==2 && !T.Health);
    T.Begin(5);assert(T.Kit==6 && T.Meds==1);
    // The player's aim trace reaches the robot's hull at close distance.
    T.X=-2;T.Y=9.7f;
    assert(T.Knife());
    T.Move(.26f,0,0,0,false);
    assert(T.Stab(0,1.4f) && T.Hits==1 && !T.Target(0).Alive);
    assert(!T.Shots && T.Rounds==T.Capacity() && !T.Accuracy());
}

static void TestGrenade()
{
    FHFTraining T;
    auto Wait=[&](float D) { T.Move(D,0,0,0,false); };
    auto FullThrow=[&](float Pitch)
    {
        assert(T.ThrowGrenade(0,Pitch));
        Wait(.5f);Wait(.5f);Wait(.5f);Wait(.47f);
        assert(!T.Fuse && T.Blast>1.14f);
    };
    static_assert(FHFTraining::FullKit==15 && FHFTraining::Grenade==8);
    assert(T.SetKit(15));
    for (int Stage : {0,1,2,3,4,6,7})
    {
        T.Begin(Stage);
        assert(!T.ThrowGrenade(0,0) && T.Grenades==1);
    }
    T.Begin(5);
    assert(T.SetKit(7) && !T.Grenades && !T.ThrowGrenade(0,0));
    T.Begin(5);assert(T.SetKit(15));
    assert(T.Fire() && !T.ThrowGrenade(0,0));
    Wait(.2f);T.Reload();assert(!T.ThrowGrenade(0,0));
    T.Begin(5);assert(T.Knife() && !T.ThrowGrenade(0,0));
    T.Begin(5);T.Health=41;
    assert(T.StartHeal() && !T.ThrowGrenade(0,0));

    T.Begin(5);
    assert(T.ThrowGrenade(0,0) && !T.Grenades && T.Toss==.70f && !T.Fuse);
    T.ToggleSuppressor();T.Equip(1,1,true);
    assert(!T.AttachmentLeft && !T.Weapon && !T.Knife() && !T.Fire());
    Wait(.31f);assert(!T.Fuse && !T.Bounce);
    Wait(.01f);assert(T.Fuse>1.649f && T.GrenadeZ>1.5f);
    Wait(.37f);assert(T.GrenadeZ>2 && T.GrenadeY>3 && !T.Fire());
    Wait(.01f);assert(!T.Toss && !T.ThrowGrenade(0,0));
    Wait(.60f);assert(!T.Bounce);
    Wait(.05f);assert(T.Bounce && T.GrenadeY>9 && T.GrenadeZ<.2f);
    Wait(.02f);assert(!T.Bounce);
    Wait(.59f);assert(T.Fuse>0 && !T.Hits);
    Wait(.01f);assert(!T.Fuse && T.Blast>1.14f && T.GrenadeY>11 && T.GrenadeY<12.2f);
    assert(T.Hits==1 && !T.Target(0).Alive && T.Target(1).Alive);
    assert(!T.Shots && !T.Accuracy() && T.Rounds==T.Capacity());
    const float End=T.GrenadeY;
    Wait(.6f);Wait(.6f);
    assert(!T.Blast && T.GrenadeY==End && T.Hits==1 && !T.ThrowGrenade(0,0));

    // A side wall, then the front of a low box, reflect the throw.
    T.Begin(5);assert(T.ThrowGrenade(1.57079633f,0));
    Wait(.62f);Wait(.62f);Wait(.04f);
    assert(T.Bounce && T.GrenadeX>8.7f && T.GrenadeX<9.f);
    Wait(.03f);assert(!T.Bounce && T.GrenadeX<8.8f);
    T.Begin(5);T.X=4.2f;T.Y=3.8f;
    assert(T.ThrowGrenade(0,-.65f));
    Wait(.50f);assert(T.Bounce && T.GrenadeY<5.5f);
    Wait(.06f);assert(!T.Bounce && T.GrenadeY<5.2f);

    // Trigger just over a metre behind the barrier. Moving around the
    // barrier with the same range exposes the player to the same blast.
    for (float Left : {4.2f,1.5f})
    {
        T.Begin(5);T.X=Left;T.Y=4.8f;
        assert(T.ThrowGrenade(0,0));
        Wait(.4f);T.GrenadeY=7.1f;T.GrenadeZ=.2f;T.Fuse=.001f;Wait(.01f);
        assert(T.Blast>0 && ((T.Armor==50)==(Left>3)));
    }
    // Robot 1 stands on the far side of the high middle barricade.
    // Detonate on either side of its corner while still within 4 m.
    for (float A : {4.9f,4.f})
    {
        T.Begin(5);
        for (int I=0;I<9;++I) Wait(.5f);
        assert(T.ThrowGrenade(0,0));
        Wait(.5f);T.GrenadeX=A;T.GrenadeY=15.3f;T.GrenadeZ=.2f;T.Fuse=.001f;Wait(.01f);
        assert(T.Blast>0 && T.Target(1).Alive==(A>4.5f));
    }
    T.Begin(5);FullThrow(-1.5f);
    assert(T.Armor>0 && T.Armor<50 && T.Health==100);
    const int Loss=50-T.Armor;
    T.Begin(5);assert(T.SetKit(8));FullThrow(-1.5f);
    assert(T.Health==100-Loss);
    T.Begin(5);T.Health=4;FullThrow(-1.5f);
    assert(!T.Health && T.Status==2 && !T.Toss);
    T.Begin(5);assert(T.ThrowGrenade(0,0));Wait(.4f);
    T.EnemyCount=1;T.EnemyShots[0]={0,0,150,0,11,1.4f,0,0,1.35f,true,false};
    Resolve(T,true);
    assert(T.Status==2 && !T.Fuse && !T.Toss && !T.Blast);
    for (float Time : {.2f,.5f})
    {
        T.Begin(5);assert(T.ThrowGrenade(0,0));Wait(Time);Walk(T,.4f,0,-1);
        assert(T.Stage==6 && !T.Fuse && !T.Toss && !T.Blast && T.Grenades==1);
    }

    // Shots can end the current wave during flight. A blast at the same
    // coordinates cannot touch the replacements or inflate gun accuracy.
    T.Begin(5);assert(T.ThrowGrenade(0,0));Wait(.5f);Wait(.2f);
    auto Shoot=[&](int I){assert(T.Fire());T.Hit(I);Wait(.15f);};
    Shoot(0);Shoot(1);
    assert(T.Wave==2 && T.Fuse>0);
    Wait(.5f);Wait(.5f);
    assert(T.Blast>0 && T.Hits==2 && T.Target(0).Alive && T.Accuracy()==100);
    // Throw at the armored first robot in wave three. The last kill
    // defers the results panel until both clients can show the blast.
    T.Begin(5);Shoot(0);Shoot(1);Shoot(0);Shoot(1);Shoot(2);
    Shoot(1);Shoot(1);Shoot(2);Shoot(2);
    assert(T.Wave==3 && T.Hits==7 && T.Target(0).Alive);
    FullThrow(0);
    assert(T.Hits==8 && !T.Status && !T.Fire() && !T.EnemyCount);
    Wait(.6f);assert(!T.Status && T.Blast>0);
    Wait(.27f);assert(T.Status==1 && T.Medal()>0 && T.Shots==9 && T.Accuracy()==100);
}

int main()
{
    TestGrenade();
    TestKit();
    TestCampus();
    TestCombat();
    TestZoom();
    TestHandling();
    FHFTraining T;
    for(int Stage : {0,1,2,4,5})
    {
        T.Begin(Stage);
        assert(T.Goal>0 && T.Status==0 && T.Fire());
        T.Hit(0); T.Hit(0);
        assert(T.Hits==1);
        for(int Iter=0; Iter<30 && !T.Status; ++Iter)
        {
            T.Move(.2f,0,0,0,false);
            for(int I=0; I<T.Count(); ++I)
                if(T.Target(I).Alive && T.Fire()) T.Hit(I);
            if(!T.Rounds) T.Reload();
        }
        assert(T.Status==1 && T.Hits==T.Goal && T.Medal()>0 && T.Accuracy()==100);
    }
    T.Begin(2);
    for(int N=0;N<2;N++) T.Move(.38f,-1,0,0,false);
    for(int N=0;N<4;N++) T.Move(.5f,0,1,0,false);
    assert(T.Y<6 && T.Prompt==1);
    T.Use();T.Move(.6f,0,0,0,false);T.Move(.63f,0,1,0,false);
    assert(T.Door[0]==1 && T.Y>7.8f);
    T.Begin(3);
    T.Move(.64f,0,1,0,true);T.Move(.1f,0,1,0,true);
    assert(T.Prompt==3 && T.Hits==0);
    T.Jump();T.Move(.6f,0,1,0,true);T.Move(.55f,0,1,0,true);
    assert(T.Prompt==4 && T.Hits==1);
    T.Use();T.Move(.64f,0,1,0,true);T.Move(.6f,0,1,0,true);T.Move(.5f,0,1,0,true);
    assert(T.Prompt==5 && T.Hits==2);
    T.Duck();T.Move(.63f,0,1,0,true);T.Move(.63f,0,1,0,true);T.Move(.5f,0,1,0,true);
    assert(T.Status==1 && T.Hits==4);
    T.Continue();Walk(T,40,0,-1);
    assert(T.Stage==7 && T.Y< -6); // Return through the tunnel and over both barriers.
    // Press each action once, on the first frame with its prompt.
    for (bool Sprint : {false,true})
        for (float Frame : {.016f,.03f,.16f})
        {
            T.Begin(3);
            int Last=0;
            for (int N=0;N<900 && !T.Status;++N)
            {
                T.Move(Frame,0,1,0,Sprint);
                if (T.Prompt<=Last) continue;
                Last=T.Prompt;
                if (Last==3) T.Jump();
                if (Last==4) T.Use();
                if (Last==5) { T.Duck();assert(T.Slide>0); }
            }
            assert(T.Status==1 && Last==5);
        }
    T.Begin(6);T.Equip(2,1,true);
    assert(T.Rounds==6 && T.Zoom()>5 && T.Fire());
    T.Hit(2);assert(T.Hits==1 && T.Target(2).Alive && !T.Status);
    T.Begin(4);assert(T.Drop(100)>T.Drop(40) && T.Drift(100)>0);
    std::puts("OK: grenade, vest, knife, first aid, campus routes, six stages, doors, obstacles, three enemy weapons, cover, reloads and trajectory.");
}
