#include "HFSentry.h"

#include "HFAudio.h"
#include "HFCampus.h"
#include "HFImpacts.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    UStaticMesh* SentryMesh(const FString& Name)
    {
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Serra/V03/SM_%s.SM_%s"),*Name,*Name));
    }

    constexpr HFAudio::ECue SentryReports[]={
        HFAudio::ECue::Shot07,HFAudio::ECue::Shot09,HFAudio::ECue::Shot12
    };
    constexpr HFAudio::ECue SentryReloads[]={
        HFAudio::ECue::Reload07,HFAudio::ECue::Reload09,HFAudio::ECue::Reload12
    };
}

AHFSentry::AHFSentry()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Tags.Add(TEXT("HFPlate"));
    Chassis=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Robot"));
    SetRootComponent(Chassis);
    Chassis->SetMobility(EComponentMobility::Movable);
    Chassis->SetCollisionProfileName(TEXT("BlockAll"));
    Chassis->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Chassis->SetGenerateOverlapEvents(false);
    Gun=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MountedWeapon"));
    Gun->SetupAttachment(Chassis);
    Magazine=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MountedMagazine"));
    Magazine->SetupAttachment(Gun);
    Tracer=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShotTrace"));
    Tracer->SetupAttachment(Chassis);
    Tracer->SetAbsolute(true,true,true);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Tracer->SetStaticMesh(Cube.Object);
    Tracer->SetCastShadow(false);
    Tracer->SetVisibility(false);
    for (auto* Part : {Gun.Get(),Magazine.Get(),Tracer.Get()})
    {
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
    }
    Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    Light->SetupAttachment(Gun);
    Light->SetLightColor(FLinearColor(1.f,.44f,.12f));
    Light->SetCastShadow(false);
    Light->SetAttenuationRadius(320.f);
    Light->SetIntensity(5800.f);
    Light->SetVisibility(false);
}

void AHFSentry::BeginPlay()
{
    Super::BeginPlay();
    Chassis->SetStaticMesh(SentryMesh(TEXT("Bot_Linked")));
    for (const TCHAR* Model : {TEXT("07"),TEXT("09"),TEXT("12")})
    {
        Weapons.Add(SentryMesh(FString(TEXT("MountedBody"))+Model));
        Magazines.Add(SentryMesh(FString(TEXT("Mag"))+Model));
    }
    if (auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFChip.M_HFChip")))
    {
        auto* Streak=UMaterialInstanceDynamic::Create(Mat,this);
        Streak->SetVectorParameterValue(TEXT("ImpactTint"),FLinearColor(1.f,.53f,.12f));
        Streak->SetScalarParameterValue(TEXT("ImpactGlow"),38000.f);
        Tracer->SetMaterial(0,Streak);
    }
    Attenuation=NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bSpatialize=true;
    Attenuation->Attenuation.bAttenuate=true;
    Attenuation->Attenuation.AttenuationShapeExtents=FVector(320,0,0);
    Attenuation->Attenuation.FalloffDistance=4200.f;
    Hide();
}

void AHFSentry::Hide()
{
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    Tracer->SetVisibility(false);
    Light->SetVisibility(false);
    SetActorTickEnabled(false);
    TrailLeft=0.f;
    bCycling=false;
    if (ReloadVoice.IsValid()) ReloadVoice->Stop();
    ReloadVoice.Reset();
}

void AHFSentry::Present(const FHFMark& Mark,const FVector& Eye,bool bPreview)
{
    if (!Mark.Alive || Weapons.IsEmpty())
    {
        if (!IsHidden()) Hide();
        return;
    }
    if (IsHidden()) SetActorHiddenInGame(false);
    SetActorEnableCollision(!bPreview);
    const FVector Position=HFCampus::Point(5,Mark.X,Mark.Y,Mark.Z);
    // The robot's model faces -X, while the weapon bodies face +X.
    const float Yaw=static_cast<float>((Position-Eye).Rotation().Yaw);
    SetActorLocationAndRotation(Position,FRotator(0,Yaw,0));
    if (Equipped!=Mark.Gun)
    {
        Equipped=FMath::Clamp(int32(Mark.Gun),0,2);
        Gun->SetStaticMesh(Weapons[Equipped].Get());
        Magazine->SetStaticMesh(Magazines[Equipped].Get());
        constexpr float Reach[]={70.f,57.f,91.f};
        Light->SetRelativeLocation(FVector(Reach[Equipped],0,-9.7));
    }
    const float Kick=FMath::Clamp(Mark.Muzzle*12.f,0.f,1.f);
    Gun->SetRelativeLocationAndRotation(FVector(Kick*2.8,-31,149.7),FRotator(2.5f*Kick,180,0));
    const bool bReload=Mark.Reload>0.f;
    if (!bReload && bCycling && ReloadVoice.IsValid()) ReloadVoice->Stop();
    if (bReload && !bCycling)
    {
        ReloadVoice=HFAudio::Play(this,SentryReloads[Equipped],.33f,1.f,&Position,Attenuation);
    }
    bCycling=bReload;
    const float Phase=1.f-Mark.Reload/FHFTraining::ReloadDuration;
    const float Release=FMath::SmoothStep(.12f,.37f,Phase)-FMath::SmoothStep(.58f,.79f,Phase);
    Magazine->SetRelativeLocation(FVector(-4,0,-24)*Release);
    Magazine->SetVisibility(!bReload || Phase<.37f || Phase>.58f);
}

bool AHFSentry::Fire(const FHFEnemyShot& Shot,AHFImpacts* Impacts,bool bWet)
{
    const FVector Start=HFCampus::Point(5,Shot.X,Shot.Y,Shot.Z);
    const FVector Aim=HFCampus::Point(5,Shot.AimX,Shot.AimY,Shot.AimZ);
    const FVector Direction=(Aim-Start).GetSafeNormal();
    const FVector End=Shot.OnTarget ? Aim : Start+Direction*7000.;
    // Confirm actual triangle visibility before the deterministic simulation
    // applies damage. A missed round continues to the backstop or terrain.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HFSentryShot),true,this);
    Query.bReturnFaceIndex=true;
    FHitResult Hit;
    const bool bBlocked=GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Query);
    if (bBlocked && Impacts) Impacts->Strike(Hit,Cast<AHFSentry>(Hit.GetActor())!=nullptr,bWet);
    const FVector Stop=bBlocked ? FVector(Hit.ImpactPoint) : End;
    HFAudio::Play(this,SentryReports[FMath::Clamp(int32(Shot.Gun),0,2)],.64f,
        FMath::FRandRange(.97f,1.03f),&Start,Attenuation);
    Light->SetVisibility(true);
    const double Travel=FVector::Dist(Stop,Start);
    const double Length=FMath::Min(Travel,165.);
    Tracer->SetWorldTransform(FTransform(Direction.Rotation(),Start+Direction*Length*.5,
        FVector(Length,.65,.65)*.01));
    Tracer->SetVisibility(Length>1.);
    TrailLeft=.062f;
    SetActorTickEnabled(true);
    return !bBlocked;
}

void AHFSentry::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // A hitch must not consume the whole flash before its first draw.
    TrailLeft-=TrailLeft>.061f ? FMath::Min(.02f,DeltaSeconds) : DeltaSeconds;
    if (TrailLeft<.032f) Tracer->SetVisibility(false);
    if (TrailLeft<=0.f)
    {
        Light->SetVisibility(false);
        SetActorTickEnabled(false);
    }
}
