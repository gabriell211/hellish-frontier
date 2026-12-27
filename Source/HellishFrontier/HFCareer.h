#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "HFCareer.generated.h"

// Only local progression persists. The world, pending shots and timers reset.
UCLASS()
class HELLISHFRONTIER_API UHFCareer : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    TArray<int32> Records;
    UPROPERTY(SaveGame)
    TArray<int32> Medals;
    UPROPERTY(SaveGame)
    TArray<float> BestTimes;
    UPROPERTY(SaveGame)
    int32 Gun = 0;
    UPROPERTY(SaveGame)
    int32 Optic = 0;
    UPROPERTY(SaveGame)
    bool bSuppressor = false;
    UPROPERTY(SaveGame)
    int32 Kit = 15;
    UPROPERTY(SaveGame)
    int32 KitVersion = 0;

    void Initialize()
    {
        // Older slots lack KitVersion. Keep the player's three original
        // choices and enable the grenade only on the first upgrade.
        if (KitVersion<2)
        {
            Kit |= 8;
            KitVersion=2;
        }
        Kit &= 15;
        Records.SetNumZeroed(6);
        Medals.SetNumZeroed(6);
        BestTimes.SetNumZeroed(6);
        for (int32 Index=0; Index<6; ++Index)
        {
            Records[Index]=FMath::Clamp(Records[Index],0,1000);
            Medals[Index]=FMath::Clamp(Medals[Index],0,3);
            if (!FMath::IsFinite(BestTimes[Index]) || BestTimes[Index]<0.f) BestTimes[Index]=0.f;
        }
    }

    bool Graduated() const { return Medals.Num()==6 && !Medals.Contains(0); }
};
