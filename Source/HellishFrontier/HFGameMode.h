#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HFGameMode.generated.h"

class AHFWeather;
class AHFImpacts;
class AHFPickup;
class UPointLightComponent;
class UStaticMeshComponent;
class UStaticMesh;
class FHFTraining;

UCLASS()
class HELLISHFRONTIER_API AHFGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AHFGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    void Sync(const FHFTraining& Session);
    int32 TargetIndex(const AActor* Actor) const;
    AHFWeather* GetWeather() const;
    AHFImpacts* GetImpacts() const;
    void ResetDamage();

private:
    UPROPERTY(Transient)
    TMap<FName,TObjectPtr<UStaticMeshComponent>> Areas;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Doors;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Targets;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Posts;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPointLightComponent>> TargetLights;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPointLightComponent>> RoomLights;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Plate;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Bot;
    UPROPERTY(Transient)
    TObjectPtr<AHFWeather> Weather;
    UPROPERTY(Transient)
    TObjectPtr<AHFImpacts> Impacts;
    UPROPERTY(Transient)
    TObjectPtr<AHFPickup> Pickup;

    int32 Area = INDEX_NONE;
    bool bTour = false;
    void AddTarget();
    void SelectArea(int32 Stage, bool bExplore);
};
