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

int main()
{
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
    T.Begin(5);
    T.Move(.4f,1,0,0,false);
    for(int I=0;I<45 && T.Threat()<0; ++I) T.Move(.1f,0,0,0,false);
    assert(T.Threat()==0);
    T.Move(.5f,-1,0,0,false);T.Move(.5f,0,0,0,false);T.Move(.24f,0,0,0,false);
    assert(T.Health==100);
    T.Begin(5);T.Move(.5f,1,0,0,false);
    for(int N=0;N<140;N++) T.Move(.6f,0,0,0,false);
    assert(T.Status==2 && T.Health==0);
    T.Begin(6);T.Equip(2,1,true);
    assert(T.Rounds==6 && T.Zoom()>5 && T.Fire());
    T.Hit(2);assert(T.Hits==1 && T.Target(2).Alive && !T.Status);
    T.Begin(4);assert(T.Drop(100)>T.Drop(40) && T.Drift(100)>0);
    std::puts("OK: six stages, doors, obstacles, bots, zoom, reload, suppressor and trajectory.");
}
