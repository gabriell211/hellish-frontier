#include <initializer_list>
#include "../Source/HellishFrontier/HFTraining.h"
#include <cassert>
#include <cstdio>

int main()
{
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
    std::puts("OK: six tests, doors, obstacle order, bot defeat, equipment, trajectory.");
}
