#pragma once

#include "CoreMinimal.h"
#include "HFTraining.h"

namespace HFCampus
{
    // Simulation coordinates are sector-local metres. Keep exactly one
    // conversion to shared Unreal centimetres for every prop, view and shot.
    inline FVector Point(int32 Sector,float X=0.f,float Y=0.f,float Z=0.f)
    {
        return FVector(Y+FHFTraining::OriginY(Sector),X+FHFTraining::OriginX(Sector),Z)*100.;
    }

    inline FVector Eye(const FHFTraining& Session)
    {
        return Point(Session.Stage,Session.X,Session.Y,Session.Z+Session.Eye);
    }
}
