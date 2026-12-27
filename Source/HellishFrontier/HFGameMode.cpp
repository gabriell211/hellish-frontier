#include "HFGameMode.h"

#include "HFCharacter.h"
#include "HFHUD.h"
#include "HFImpacts.h"
#include "HFPickup.h"
#include "HFTraining.h"
#include "HFWeather.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInterface.h"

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

    UStaticMesh* FindModel(const FString& Name)
    {
        const FString Asset = FString::Printf(TEXT("/Game/Serra/V03/SM_%s.SM_%s"), *Name,*Name);
        return LoadObject<UStaticMesh>(nullptr,*Asset);
    }

    UStaticMeshComponent* Place(UWorld* World, const FString& Name,
        const FVector& Position = FVector::ZeroVector)
    {
        auto* Part = MakePart<UStaticMeshComponent>(World,Position);
        const bool bSky=Name==TEXT("Hills");
        const bool bMovable=bSky || Name==TEXT("Door");
        Part->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
        Part->SetStaticMesh(FindModel(bSky ? TEXT("Hills_Panorama") : Name));
        if (bSky)
        {
            Part->SetCastShadow(false);
            Part->SetCanEverAffectNavigation(false);
        }
        Part->SetCollisionProfileName(bSky ? TEXT("NoCollision") : TEXT("BlockAll"));
        Part->SetGenerateOverlapEvents(false);
        Part->GetOwner()->Tags.Add(TEXT("HFOutdoor"));
        if (Name==TEXT("Stands")) Part->GetOwner()->Tags.Add(TEXT("HFStands"));
        if (Name==TEXT("Range")) Part->GetOwner()->Tags.Add(TEXT("HFRange"));
        Part->RegisterComponent();
        return Part;
    }

    void Show(UStaticMeshComponent* Part, bool bVisible, bool bSolid)
    {
        Part->GetOwner()->SetActorHiddenInGame(!bVisible);
        Part->SetCollisionEnabled(bVisible && bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    }

    AHFWeather* Morning(UWorld* World)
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
        auto* SkyController = World->SpawnActor<AHFWeather>();
        if (SkyController) SkyController->SetAtmosphere(Sun,Fill,Fog);
        return SkyController;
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
    Areas.Add(TEXT("Outpost"),Place(GetWorld(),TEXT("Outpost")));
    GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,92),FRotator::ZeroRotator);
}

void AHFGameMode::StartPlay()
{
    UWorld* World = GetWorld();
    for (const TCHAR* Name : {TEXT("Village"),TEXT("Stands"),TEXT("Hills"),
         TEXT("Palms"),TEXT("Range"),TEXT("Urban"),TEXT("Course"),TEXT("Workshop")})
        Areas.Add(FName(Name),Place(World,Name));
    Doors.Add(Place(World,TEXT("Door"),FVector(600,-380,0)));
    Doors.Add(Place(World,TEXT("Door"),FVector(600,220,0)));
    Plate=FindModel(TEXT("Plate"));
    Bot=FindModel(TEXT("Bot"));
    for (int32 Side : {-1,1})
    {
        auto* Lamp = MakePart<UPointLightComponent>(World,FVector(220,Side*165,296));
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetAttenuationRadius(850.f);
        Lamp->SetLightColor(FLinearColor(1.f,.79f,.57f));
        Lamp->SetIntensity(16500.f);
        Lamp->SetCastShadow(false);
        Lamp->RegisterComponent();
        RoomLights.Add(Lamp);
    }
    Pickup=World->SpawnActor<AHFPickup>();
    Weather=Morning(World);
    Impacts=World->SpawnActor<AHFImpacts>();
    SelectArea(0,false);
    Super::StartPlay();
}

AHFWeather* AHFGameMode::GetWeather() const { return Weather.Get(); }
AHFImpacts* AHFGameMode::GetImpacts() const { return Impacts.Get(); }

void AHFGameMode::ResetDamage()
{
    if (Impacts) Impacts->Clear();
    if (Pickup) Pickup->Restore();
}

void AHFGameMode::SelectArea(int32 Stage, bool bExplore)
{
    Area=Stage;
    bTour=bExplore;
    const bool bVillage = Stage==0 || Stage==5;
    if (Pickup)
    {
        Pickup->SetActorHiddenInGame(!bVillage);
        Pickup->SetActorEnableCollision(bVillage);
    }
    for (auto& Pair : Areas)
    {
        const FName Id = Pair.Key;
        const bool bShow = Id==TEXT("Hills") ||
            (bVillage && (Id==TEXT("Village") || Id==TEXT("Outpost") ||
                          Id==TEXT("Palms"))) ||
            (Stage==0 && !bExplore && Id==TEXT("Stands")) ||
            ((Stage==1 || Stage==4) && Id==TEXT("Range")) ||
            (Stage==2 && Id==TEXT("Urban")) ||
            (Stage==3 && Id==TEXT("Course")) ||
            (Stage==6 && Id==TEXT("Workshop"));
        // Leaves and trunks now receive both rain and projectile queries.
        Show(Pair.Value,bShow,Id!=TEXT("Hills"));
    }
    for (UPointLightComponent* Lamp : RoomLights) Lamp->SetVisibility(Stage==6);
    for (UStaticMeshComponent* Door : Doors) Show(Door,Stage==2,true);
    if (Weather) Weather->ChangeStage(Stage);
}

void AHFGameMode::AddTarget()
{
    UWorld* World=GetWorld();
    auto* Face = MakePart<UStaticMeshComponent>(World);
    Face->SetMobility(EComponentMobility::Movable);
    Face->SetCollisionProfileName(TEXT("BlockAll"));
    Face->SetGenerateOverlapEvents(false);
    Face->GetOwner()->Tags.Add(TEXT("HFPlate"));
    Face->RegisterComponent();
    Targets.Add(Face);

    auto* Glow=MakePart<UPointLightComponent>(World);
    Glow->SetMobility(EComponentMobility::Movable);
    Glow->SetVisibility(false);
    Glow->SetAttenuationRadius(195.f);
    Glow->SetCastShadow(false);
    Glow->SetLightColor(FLinearColor(1.f,.23f,.046f));
    Glow->RegisterComponent();
    TargetLights.Add(Glow);

    auto* Post = MakePart<UStaticMeshComponent>(World);
    Post->SetMobility(EComponentMobility::Movable);
    Post->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Post->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_Ferro.M_Ferro")));
    Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Post->RegisterComponent();
    Posts.Add(Post);
}

int32 AHFGameMode::TargetIndex(const AActor* Actor) const
{
    for (int32 I=0; I<Targets.Num(); ++I)
        if (Actor==Targets[I]->GetOwner()) return I;
    return INDEX_NONE;
}

void AHFGameMode::Sync(const FHFTraining& Session)
{
    if (Area==INDEX_NONE) return; // StartPlay builds the campus before the first tick.
    // Follow the camera's translation only. Turning must reveal a different
    // part of the panorama, while walking, jumping and sliding add no parallax.
    static const FName Horizon(TEXT("Hills"));
    Areas.FindChecked(Horizon)->SetWorldLocation(FVector(Session.Y,Session.X,Session.Z+Session.Eye)*100.);
    if (Session.Stage!=Area || Session.Exploring!=bTour)
        SelectArea(Session.Stage,Session.Exploring);
    if (Area==2)
        for (int32 I=0; I<Doors.Num(); ++I)
            Doors[I]->SetWorldRotation(FRotator(0,-90.f*Session.Door[I],0));

    const int32 Desired = bTour ? 0 : Session.Count();
    while (Targets.Num()<Desired) AddTarget();
    for (int32 I=0; I<Targets.Num(); ++I)
    {
        auto* Face=Targets[I].Get();
        auto* Glow=TargetLights[I].Get();
        auto* Post=Posts[I].Get();
        const FHFMark Mark=Session.Target(I);
        const bool bAlive=I<Desired && Mark.Alive;
        if (Face->GetOwner()->IsHidden()==bAlive)
            Show(Face,bAlive,true);
        const bool bGlow=bAlive && Mark.Flash>0.f && (Area==5 || Area==6);
        const bool bPost=bAlive && (Area==1 || Area==2 || Area==4 || Area==6);
        Glow->SetVisibility(bGlow);
        Post->SetVisibility(bPost);
        if (!bAlive) continue;
        const FVector Position = FVector(Mark.Y,Mark.X,Mark.Z)*100.;
        const bool bBot=Area==5;
        UStaticMesh* Model = bBot ? Bot.Get() : Plate.Get();
        if (Face->GetStaticMesh()!=Model) Face->SetStaticMesh(Model);
        const float Facing=bBot ? static_cast<float>(
            FVector(Mark.Y-Session.Y,Mark.X-Session.X,0).Rotation().Yaw) : 0.f;
        Face->SetWorldTransform(FTransform(FRotator(0,Facing,0),Position,FVector(Mark.Scale)));
        if (bGlow)
        {
            Glow->SetWorldLocation(bBot ?
                Face->GetComponentTransform().TransformPosition(FVector(-72,-31,115)) :
                Position+FVector(-12,0,0));
            Glow->SetIntensity(bBot ? 4000.f : 600.f*Mark.Flash/.35f);
        }
        if (bPost)
        {
            const float Height=FMath::Max(.1f,Mark.Z);
            Post->SetWorldLocation(Position+FVector(8,0,-50.f*Height));
            Post->SetWorldScale3D(FVector(.041,.041,Height));
        }
    }
}
