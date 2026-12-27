#include "HFPickup.h"

#include "HFAudio.h"
#include "HFImpacts.h"
#include "HFVehicle.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"

namespace
{
    UStaticMesh* VehicleModel(int32 Part,int32 Step=0)
    {
        const FString Name=FString::Printf(TEXT("SM_%s_%02d"),ANSI_TO_TCHAR(HFVehicle::Names[Part]),Step);
        const FString Path=FString::Printf(TEXT("/Game/Serra/V03/%s.%s"),*Name,*Name);
        return LoadObject<UStaticMesh>(nullptr,*Path);
    }

    FVector CabPoint(double Right,double Rear,double Height)
    {
        const auto P=HFVehicle::ToStreet({Right,Rear,Height});
        return FVector(P.Y,P.X,P.Z)*100.;
    }
}

AHFPickup::AHFPickup()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TruckOrigin")));
    Tags.Add(TEXT("HFPickup"));
    Tags.Add(TEXT("HFOutdoor"));
}

void AHFPickup::BeginPlay()
{
    Super::BeginPlay();
    auto AddPart=[this](UStaticMesh* Model)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        Part->SetupAttachment(GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionProfileName(TEXT("BlockAll"));
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Model);
        Part->RegisterComponent();
        return Part;
    };
    for (int32 I=0; I<HFVehicle::Wheel; ++I) Panels.Add(AddPart(VehicleModel(I)));
    for (int32 I=0; I<=HFVehicle::Steps; ++I) Profiles.Add(VehicleModel(HFVehicle::Wheel,I));
    for (int32 I=0; I<4; ++I) Wheels.Add(AddPart(Profiles[0]));
    Restore();
}

void AHFPickup::Restore()
{
    for (auto& Sound : Sounds) if (Sound.IsValid()) Sound->Stop();
    Sounds.Reset();
    for (UStaticMeshComponent* Panel : Panels)
    {
        Panel->SetVisibility(true);
        Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
    for (float& T : Elapsed) T=-1.f;
    if (Wheels.Num()==4) Pose();
    SetActorTickEnabled(false);
}

bool AHFPickup::DamagePart(const FHitResult& Hit,EHFSurface& Surface,USoundAttenuation* Attenuation)
{
    auto* Part=Hit.GetComponent();
    for (int32 I=1; I<Panels.Num(); ++I)
    {
        if (Panels[I].Get()!=Part) continue;
        // Remove query geometry immediately. A second shot can reach the
        // seats, rear window or scenery even while the first shards fall.
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetVisibility(false);
        Surface=EHFSurface::Glass;
        const float Gain=I<=HFVehicle::RearWindow ? .82f : .49f;
        const FVector At=Hit.ImpactPoint;
        Sounds.Add(HFAudio::Play(this,HFAudio::ECue::GlassBreak,Gain,1.f,&At,Attenuation));
        return true;
    }
    if (Surface!=EHFSurface::Rubber && Surface!=EHFSurface::Stone) return false;
    for (int32 I=0; I<Wheels.Num(); ++I)
    {
        if (Wheels[I].Get()!=Part || Elapsed[I]>=0.f) continue;
        // The recesses inside the steel rim also use the dark rubber material.
        const FVector Local=Part->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
        if (Local.X*Local.X+Local.Z*Local.Z<20.7*20.7) return false;
        Surface=EHFSurface::Rubber;
        Elapsed[I]=0.f;
        SetActorTickEnabled(true);
        const FVector At=Hit.ImpactPoint;
        Sounds.Add(HFAudio::Play(this,HFAudio::ECue::TireLeak,.79f,1.f,&At,Attenuation));
        return true;
    }
    return false;
}

void AHFPickup::Pose()
{
    using namespace HFVehicle;
    double D[4];
    for (int32 I=0; I<4; ++I)
    {
        const float T=FMath::Clamp(Elapsed[I]/LeakSeconds,0.f,1.f);
        const float Flat=T*(2.f-T);
        D[I]=Drop*Flat;
        auto* WheelPart=Wheels[I].Get();
        UStaticMesh* Profile=Profiles[FMath::RoundToInt(Flat*Steps)].Get();
        if (Profile && Profile!=WheelPart->GetStaticMesh()) WheelPart->SetStaticMesh(Profile);
        const FVector Centre=CabPoint(I<2 ? -Track : Track,I%2 ? Back : Front,Hub-D[I]);
        const FQuat Facing(FVector::UpVector,(I<2 ? UE_DOUBLE_PI : 0.)-Angle);
        WheelPart->SetRelativeLocationAndRotation(Centre,Facing);
    }
    const auto A=Attitude(D);
    const FVector Pivot=CabPoint(0.,(Front+Back)*.5,Hub);
    const FQuat Frame(FVector::UpVector,-Angle);
    const FVector Normal=Frame.RotateVector(FVector(A.Longitudinal,A.Right,1.).GetSafeNormal());
    const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,Normal);
    const FVector Shift=Pivot-Tilt.RotateVector(Pivot)-FVector(0,0,A.Heave*100.);
    for (UStaticMeshComponent* Panel : Panels) Panel->SetRelativeLocationAndRotation(Shift,Tilt);
}

void AHFPickup::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    bool bChanging=false;
    for (float& T : Elapsed)
    {
        if (T<0.f || T>=HFVehicle::LeakSeconds) continue;
        T=FMath::Min(HFVehicle::LeakSeconds,T+DeltaSeconds);
        bChanging|=T<HFVehicle::LeakSeconds;
    }
    Pose();
    if (!bChanging) SetActorTickEnabled(false);
}
