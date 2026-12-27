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
enum class EHFSurface : uint8;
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
    EHFSurface Surface;
    bool bChecked=false;
};

struct FHFDrip
{
    FHFRainPath Path;
    float Delay;
    float Radius;
    bool bEave;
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
    void NextSky();
    void ChangeStage(int32 Stage);
    FString Describe() const;
    bool IsRaining() const { return bRaining || Strength>.2f; }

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

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Eaves;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Leaves;
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> EaveLoop;
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> LeafLoop;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Skyline;

    FHFRainAudio Sound;
    int32 Area = 0;
    int32 SkyMode = 0;
    float Cycle = 0.f;
    float NextBolt = 0.f;
    float ThunderLeft = 0.f;
    float Lightning = 0.f;
    TArray<FHFRainPath> Paths;
    TArray<FHFDrip> Drips;
    TArray<FHFSplash> Splashes;
    FRandomStream SprayRandom{7408};
    int32 NextSplash = 0;
    TArray<FTransform> Poses;
    float Strength = 0.f;
    float LocalTimer = 0.f;
    bool bRaining = false;
    bool bPrepared = false;

    void PrepareSurfaces();
    void PrepareRain();
    void UpdateAtmosphere();
    void UpdateRainSound();
    void UpdateLocalRain(float DeltaSeconds);
    void UpdateDrips(float DeltaSeconds, float Gravity);
    void Spray(const FHFRainPath& Path, float AgeAtStart, float Gravity);
    void UpdateSplashes(float DeltaSeconds, float Gravity);
};
