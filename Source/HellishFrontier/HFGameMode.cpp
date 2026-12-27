#include "HFGameMode.h"

#include "HFCharacter.h"
#include "HFHUD.h"
#include "HFWeather.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"

namespace
{
    template<class T>
    T* MakePart(UWorld* World, const FVector& Position = FVector::ZeroVector,
                const FRotator& Rotation = FRotator::ZeroRotator)
    {
        AActor* Actor = World->SpawnActor<AActor>();
        T* Part = NewObject<T>(Actor);
        Actor->SetRootComponent(Part);
        Actor->AddInstanceComponent(Part);
        Part->SetWorldLocationAndRotation(Position, Rotation);
        return Part;
    }

    void Place(UWorld* World, const FString& Name, bool bSolid,
               const FVector& Position = FVector::ZeroVector)
    {
        const FString AssetPath = FString::Printf(TEXT("/Game/Serra/V02/SM_%s.SM_%s"), *Name,*Name);
        UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, *AssetPath);
        if (!Model)
        {
            UE_LOG(LogTemp, Error, TEXT("Serra: malha ausente %s"), *AssetPath);
            return;
        }
        auto* Part = MakePart<UStaticMeshComponent>(World,Position);
        const bool bPlate = Name == TEXT("Plate");
        Part->SetMobility(bPlate ? EComponentMobility::Movable : EComponentMobility::Static);
        Part->SetStaticMesh(Model);
        if (Name == TEXT("Hills")) Part->SetCastShadow(false);
        Part->SetCollisionProfileName(bSolid ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision")));
        Part->SetGenerateOverlapEvents(false);
        if (bPlate) Part->GetOwner()->Tags.Add(TEXT("HFPlate"));
        else Part->GetOwner()->Tags.Add(TEXT("HFOutdoor"));
        if (Name == TEXT("Stands")) Part->GetOwner()->Tags.Add(TEXT("HFStands"));
        Part->RegisterComponent();
    }

    void Perimeter(UWorld* World, const FVector& Origin, const FVector& HalfSize)
    {
        auto* Wall = MakePart<UBoxComponent>(World,Origin);
        Wall->SetMobility(EComponentMobility::Static);
        Wall->SetBoxExtent(HalfSize);
        Wall->SetCollisionProfileName(TEXT("BlockAll"));
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
        Wall->SetGenerateOverlapEvents(false);
        Wall->RegisterComponent();
    }

    void Morning(UWorld* World)
    {
        auto* Sky = MakePart<USkyAtmosphereComponent>(World);
        Sky->RegisterComponent();
        auto* Sun = MakePart<UDirectionalLightComponent>(
            World,FVector(0,0,3000),FRotator(-47,153,0));
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetAtmosphereSunLight(true);
        Sun->SetIntensity(9500.f);
        Sun->SetLightSourceAngle(5.f);
        Sun->SetLightColor(FLinearColor(1.f,.962f,.895f));
        Sun->RegisterComponent();
        auto* Fog = MakePart<UExponentialHeightFogComponent>(World);
        Fog->SetMobility(EComponentMobility::Movable);
        Fog->SetFogDensity(.018f);
        Fog->SetStartDistance(850.f);
        Fog->SetVolumetricFog(true);
        Fog->RegisterComponent();
        auto* Fill = MakePart<USkyLightComponent>(World,FVector(0,0,1800));
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetRealTimeCapture(true);
        Fill->SetIntensity(1.62f);
        Fill->RegisterComponent();
        if (AHFWeather* Weather = World->SpawnActor<AHFWeather>())
            Weather->SetAtmosphere(Sun,Fill,Fog);
    }
}

AHFGameMode::AHFGameMode()
{
    DefaultPawnClass = AHFCharacter::StaticClass();
    HUDClass = AHFHUD::StaticClass();
}

void AHFGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    // Entry is empty. Install the start and floor before login and pawn placement.
    UWorld* World = GetWorld();
    Place(World,TEXT("Outpost"),true);
    World->SpawnActor<APlayerStart>(FVector(0,0,92),FRotator::ZeroRotator);
}

void AHFGameMode::StartPlay()
{
    UWorld* World = GetWorld();
    Place(World,TEXT("Village"),true);
    Place(World,TEXT("Pickup"),true);
    Place(World,TEXT("Stands"),true);
    Place(World,TEXT("Hills"),false);
    Place(World,TEXT("Palms"),false);
    for (int32 Side : {-1,1})
        Perimeter(World,FVector(1450,Side*510,280),FVector(2300,19,340));
    Perimeter(World,FVector(3440,0,280),FVector(19,640,340));
    Perimeter(World,FVector(-578,0,280),FVector(19,640,340));
    const FVector Plates[] = {
        #include "HFLayout.inl"
    };
    for (const FVector& Center : Plates) Place(World,TEXT("Plate"),true,Center);
    Morning(World);
    Super::StartPlay();
}
