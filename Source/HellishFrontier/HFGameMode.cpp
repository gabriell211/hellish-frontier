#include "HFGameMode.h"

#include "HFCharacter.h"
#include "HFCampus.h"
#include "HFSentry.h"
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
        const bool bLinked=Name==TEXT("Range") || Name==TEXT("Course") || Name==TEXT("Outpost") ||
            Name==TEXT("Urban") || Name==TEXT("Workshop");
        Part->SetStaticMesh(FindModel(bSky ? TEXT("Hills_Panorama") :
            bLinked ? Name+TEXT("_Linked") : Name));
        if (bSky)
        {
            Part->SetCastShadow(false);
            Part->SetCanEverAffectNavigation(false);
        }
        Part->SetCollisionProfileName(bSky ? TEXT("NoCollision") : TEXT("BlockAll"));
        Part->SetGenerateOverlapEvents(false);
        if (Name!=TEXT("Workshop")) Part->GetOwner()->Tags.Add(TEXT("HFOutdoor"));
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
    GetWorld()->SpawnActor<APlayerStart>(HFCampus::Point(6,0,0,.92f),FRotator::ZeroRotator);
}

void AHFGameMode::StartPlay()
{
    UWorld* World = GetWorld();
    // One physical campus. Both ranges share their asset, each in its own
    // lane. Only the scored targets change when the player crosses a gate.
    for (const TCHAR* Name : {TEXT("Village"),TEXT("Stands"),TEXT("Hills"),
         TEXT("Palms"),TEXT("Plaza")}) Areas.Add(FName(Name),Place(World,Name));
    Areas.Add(TEXT("Range"),Place(World,TEXT("Range"),HFCampus::Point(1)));
    Areas.Add(TEXT("Urban"),Place(World,TEXT("Urban"),HFCampus::Point(2)));
    Areas.Add(TEXT("Course"),Place(World,TEXT("Course"),HFCampus::Point(3)));
    Areas.Add(TEXT("Precision"),Place(World,TEXT("Range"),HFCampus::Point(4)));
    Areas.Add(TEXT("Arena"),Place(World,TEXT("Arena"),HFCampus::Point(5)));
    Areas.Add(TEXT("Workshop"),Place(World,TEXT("Workshop"),HFCampus::Point(6)));
    // Seal the open clerestory with glass. It transmits daylight, but also
    // receives a real visibility hit so rain stops above the display cases.
    auto* Glass=MakePart<UStaticMeshComponent>(World,HFCampus::Point(6,0.f,1.f,4.17f));
    Glass->SetMobility(EComponentMobility::Static);
    Glass->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Glass->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_Parabrisa.M_Parabrisa")));
    Glass->SetWorldScale3D(FVector(14.04,2.06,.026));
    Glass->SetCollisionProfileName(TEXT("BlockAll"));
    Glass->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Glass->SetGenerateOverlapEvents(false);
    Glass->RegisterComponent();
    Doors.Add(Place(World,TEXT("Door"),HFCampus::Point(2,-3.8f,6)));
    Doors.Add(Place(World,TEXT("Door"),HFCampus::Point(2,2.2f,6)));
    Plate=FindModel(TEXT("Plate"));
    for (int32 I=0; I<3; ++I) Sentries.Add(World->SpawnActor<AHFSentry>());
    const auto Illuminate=[World](const FVector& Position,float Strength,float Radius,FLinearColor Tint)
    {
        auto* Lamp=MakePart<UPointLightComponent>(World,Position);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetAttenuationRadius(Radius);
        Lamp->SetLightColor(Tint);
        Lamp->SetIntensity(Strength);
        Lamp->SetCastShadow(false);
        Lamp->RegisterComponent();
    };
    for (int32 Side : {-1,1})
    {
        Illuminate(HFCampus::Point(6,-4.f+Side*1.94f,1.95f,2.68f),7300.f,480.f,FLinearColor(1.f,.78f,.56f));
        Illuminate(HFCampus::Point(6,3.4f+Side*1.28f,4.2f,3.1f),8200.f,560.f,FLinearColor(.71f,.86f,1.f));
        Illuminate(HFCampus::Point(5,Side*8.68f,23.f,6.40f),39000.f,1450.f,FLinearColor(.79f,.84f,1.f));
    }
    Pickup=World->SpawnActor<AHFPickup>();
    Weather=Morning(World);
    Impacts=World->SpawnActor<AHFImpacts>();
    SelectArea(6,false);
    Super::StartPlay();
}

AHFWeather* AHFGameMode::GetWeather() const { return Weather.Get(); }
AHFImpacts* AHFGameMode::GetImpacts() const { return Impacts.Get(); }

void AHFGameMode::ResetDamage()
{
    if (Impacts) Impacts->Clear();
    if (Pickup) Pickup->Restore();
    for (AHFSentry* Sentry : Sentries) if (Sentry) Sentry->Hide();
    for (UStaticMeshComponent* Door : Doors) Door->SetWorldRotation(FRotator::ZeroRotator);
}

void AHFGameMode::SelectArea(int32 Stage, bool bExplore)
{
    Area=Stage;
    bTour=bExplore;
    Show(Areas.FindChecked(TEXT("Stands")),Stage==0 && !bExplore,true);
    if (Stage!=5)
        for (AHFSentry* Sentry : Sentries) if (Sentry) Sentry->Hide();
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
    if (Area==5)
    {
        for (int32 I=0; I<Sentries.Num(); ++I) if (Sentries[I].Get()==Actor) return I;
        return INDEX_NONE;
    }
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
    const FVector Eye=HFCampus::Eye(Session);
    Areas.FindChecked(Horizon)->SetWorldLocation(Eye);
    if (Session.Stage!=Area || Session.Exploring!=bTour)
        SelectArea(Session.Stage,Session.Exploring);
    if (Area==2)
        for (int32 I=0; I<Doors.Num(); ++I)
            Doors[I]->SetWorldRotation(FRotator(0,-90.f*Session.Door[I],0));

    if (Area==5 || Area==6)
    {
        for (int32 I=0; I<Sentries.Num(); ++I)
        {
            if (!Sentries[I]) continue;
            if (Area==5) Sentries[I]->Present(Session.Target(I),Eye,false);
            else if (I<2)
            {
                // Through the open doorway the first patrol is visible, but
                // combat only starts once the player enters the arena.
                FHFMark Guard{};
                Guard.X=I ? 2.f : -2.f;
                Guard.Y=I ? 18.f : 11.f;
                Guard.Alive=true;
                Guard.Gun=I;
                Sentries[I]->Present(Guard,Eye,true);
            }
        }
    }
    const int32 Desired = (bTour || Area==5) ? 0 : Session.Count();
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
        const bool bGlow=bAlive && Mark.Flash>0.f && Area==6;
        const bool bPost=bAlive && (Area==1 || Area==2 || Area==4 || Area==6);
        Glow->SetVisibility(bGlow);
        Post->SetVisibility(bPost);
        if (!bAlive) continue;
        const FVector Position=HFCampus::Point(Area,Mark.X,Mark.Y,Mark.Z);
        if (Face->GetStaticMesh()!=Plate.Get()) Face->SetStaticMesh(Plate.Get());
        Face->SetWorldTransform(FTransform(FQuat::Identity,Position,FVector(Mark.Scale)));
        if (bGlow)
        {
            Glow->SetWorldLocation(Position+FVector(-12,0,0));
            Glow->SetIntensity(600.f*Mark.Flash/.35f);
        }
        if (bPost)
        {
            const float Height=FMath::Max(.1f,Mark.Z);
            Post->SetWorldLocation(Position+FVector(8,0,-50.f*Height));
            Post->SetWorldScale3D(FVector(.041,.041,Height));
        }
    }
}

void AHFGameMode::ResolveEnemyShots(FHFTraining& Session)
{
    if (Session.Stage!=5 || Area!=5) return;
    for (int32 I=0; I<Session.EnemyCount; ++I)
    {
        const FHFEnemyShot& Shot=Session.EnemyShots[I];
        auto* Sentry=Sentries.IsValidIndex(Shot.Bot) ? Sentries[Shot.Bot].Get() : nullptr;
        const bool bClear=Sentry && Sentry->Fire(Shot,Impacts,Weather && Weather->IsRaining());
        Session.ResolveEnemy(I,bClear);
    }
}
