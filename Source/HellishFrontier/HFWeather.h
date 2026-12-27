#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HFRainAudio.h"
#include "HFWeather.generated.h"

class UAudioComponent;
class USoundWaveProcedural;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USkyLightComponent;

struct FHFRainPath
{
    FVector Start;
    FVector Contact;
    FVector Normal;
    float Distance;
    float Travel;
    float Speed;
};

struct FHFSplash
{
    FVector Origin;
    FVector Velocity;
    float Age;
    float Width;
    float Lifetime = 0.f;
};

// Single-player weather belongs to the street, independent of pawn resets.
UCLASS()
class HELLISHFRONTIER_API AHFWeather : public AActor
{
    GENERATED_BODY()

public:
    AHFWeather();
    virtual void Tick(float DeltaSeconds) override;
    void SetAtmosphere(UDirectionalLightComponent* Key, USkyLightComponent* Sky,
        UExponentialHeightFogComponent* Mist);
    void ToggleRain();

private:
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UInstancedStaticMeshComponent> Rain;

    UPROPERTY(Transient)
    TObjectPtr<UDirectionalLightComponent> Sun;

    UPROPERTY(Transient)
    TObjectPtr<USkyLightComponent> Skylight;

    UPROPERTY(Transient)
    TObjectPtr<UExponentialHeightFogComponent> Fog;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Water;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Surfaces;

    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UAudioComponent> Ambience;

    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> StreamedRain;

    FHFRainAudio Sound;
    TArray<FHFRainPath> Paths;
    TArray<FHFSplash> Splashes;
    FRandomStream SprayRandom{7408};
    int32 NextSplash = 0;
    TArray<FTransform> Poses;
    float Strength = 0.f;
    bool bRaining = false;
    bool bPrepared = false;

    void PrepareRain();
    void UpdateAtmosphere();
    void UpdateRainSound();
    void Spray(const FHFRainPath& Path, float AgeAtStart, float Gravity);
    void UpdateSplashes(float DeltaSeconds, float Gravity);
};
