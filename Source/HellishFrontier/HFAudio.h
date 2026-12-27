#pragma once

#include "Math/Vector.h"

class UObject;
class UAudioComponent;
class USoundAttenuation;
class USoundWaveProcedural;

namespace HFAudio
{
    enum class ECue
    {
        Shot, Hit, Reload07, Reload09, Reload12, ThreadOn, ThreadOff, Thunder, Clear, Final, Retry,
        Brief0, Brief1, Brief2, Brief3, Brief4, Brief5, Brief6,
        Shot07, Shot09, Shot12, StepStone1, StepStone2, StepWet1, StepWet2,
        StepWood1, StepWood2, StepDirt1, StepDirt2, Slide,
        ImpactStone, ImpactMetal, ImpactGlass, ImpactWood, ImpactLeaf,
        ImpactEarth, ImpactRubber, ImpactCloth, ImpactWater, RainEaves, RainLeaves,
        TireLeak, GlassBreak, KnifeSwing, Medkit, ArmorHit,
        GrenadeThrow, GrenadeBlast, GrenadeBounce, Count
    };

    void Preload();
    UAudioComponent* Play(const UObject* WorldContext, ECue Cue, float Volume=.65f, float Pitch=1.f,
        const FVector* Location=nullptr, USoundAttenuation* Attenuation=nullptr);
    USoundWaveProcedural* UpdateLoop(UAudioComponent* Channel, USoundWaveProcedural* Wave,
                                    ECue Cue, float Volume);
}
