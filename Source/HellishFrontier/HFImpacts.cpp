#include "HFImpacts.h"

#include "HFAudio.h"
#include "HFPickup.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

namespace HFImpact
{
    enum EBrush : int32
    {
        Stone, Spark, Shard, Splinter, Leaf, Earth, Rubber, Fibre, Drop,
        Dust, Soil, Mist, Pit, Crack, Ripple, Count
    };

    struct FBrush
    {
        int32 Capacity;
        FLinearColor Tint;
        float Glow;
        float Shape;
        FVector Scale;
    };

    // The first nine brushes are in EHFSurface order. Dimensions are cm.
    const FBrush Styles[] = {
        {64,{.41f,.34f,.27f},0,-1,{.72,1,1.24}},
        {96,{1.f,.39f,.044f},24000,-1,{.15,.15,6.4}},
        {164,{.62f,.86f,.98f},345,-1,{.11,1.35,2.8}},
        {64,{.42f,.21f,.072f},0,-1,{.31,.58,3.3}},
        {48,{.15f,.36f,.042f},0,-1,{.12,1.2,2.75}},
        {48,{.21f,.14f,.058f},0,-1,{.58,.74,1.03}},
        {32,{.027f,.022f,.019f},0,-1,{.41,.53,.98}},
        {32,{.61f,.51f,.33f},0,-1,{.09,.15,1.91}},
        {80,{.58f,.84f,1.f},1050,-1,{.31,.31,1.98}},
        {28,{.97f,.84f,.68f},560,2,{1,1,1}},
        {24,{.65f,.42f,.21f},340,2,{1,1,1}},
        {16,{.71f,.89f,1.f},885,2,{1,1,1}},
        {48,{.038f,.026f,.017f},0,0,{1,1,1}},
        {16,{.63f,.82f,.9f},120,1,{1,1,1}},
        {12,{.68f,.91f,1.f},800,3,{1,1,1}}
    };
    static_assert(UE_ARRAY_COUNT(Styles)==Count);
    constexpr HFAudio::ECue Sounds[]={
        HFAudio::ECue::ImpactStone,HFAudio::ECue::ImpactMetal,HFAudio::ECue::ImpactGlass,
        HFAudio::ECue::ImpactWood,HFAudio::ECue::ImpactLeaf,HFAudio::ECue::ImpactEarth,
        HFAudio::ECue::ImpactRubber,HFAudio::ECue::ImpactCloth,HFAudio::ECue::ImpactWater
    };
    static_assert(UE_ARRAY_COUNT(Sounds)==Dust);
    const FTransform Hidden(FQuat::Identity,FVector(0,0,-300),FVector(.0001));
}

AHFImpacts::AHFImpacts()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ImpactOrigin")));
    // Keep both engine shapes reachable when cooking a standalone game.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    Cube=Block.Object;
    Plane=Quad.Object;
}

EHFSurface AHFImpacts::SurfaceAt(const FHitResult& Hit)
{
    auto* Part=Hit.GetComponent();
    if (!Part || Hit.FaceIndex==INDEX_NONE) return EHFSurface::Stone;
    int32 Section=INDEX_NONE;
    UMaterialInterface* Slot=Part->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex,Section);
    const UMaterial* Base=Slot ? Slot->GetMaterial() : nullptr;
    if (!Base) return EHFSurface::Stone;
    const FName Id=Base->GetFName();
    // The truck reuses tile and stucco colours for rust and chipped paint.
    if ((Id==TEXT("M_Telha") || Id==TEXT("M_Ocre")) && Hit.GetActor() &&
        Hit.GetActor()->ActorHasTag(TEXT("HFPickup"))) return EHFSurface::Metal;
    if (Hit.ImpactNormal.Z>.85 && Hit.ImpactPoint.Z<3.)
    {
        if (Id==TEXT("M_Musgo") || Id==TEXT("M_Mata")) return EHFSurface::Earth;
        if (Hit.ImpactPoint.X>100. && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("HFRange")) &&
            (Id==TEXT("M_Reparo") || Id==TEXT("M_Pedra"))) return EHFSurface::Earth;
    }
    if (Id==TEXT("M_Telha")) return EHFSurface::Roof;
    if (Id==TEXT("M_Rua")) return EHFSurface::Street;
    if (Id==TEXT("M_Parabrisa") || Id==TEXT("M_Vidro") || Id==TEXT("M_Lente") ||
        Id==TEXT("M_Lanterna") || Id==TEXT("M_Luz")) return EHFSurface::Glass;
    if (Id==TEXT("M_Pneu")) return EHFSurface::Rubber;
    if (Id==TEXT("M_Banco") || Id==TEXT("M_Cordao") || Id==TEXT("M_Juta") ||
        Id==TEXT("M_JutaGasta") || Id==TEXT("M_JutaClara")) return EHFSurface::Cloth;
    if (Id==TEXT("M_Madeira") || Id==TEXT("M_Indigo") || Id==TEXT("M_PortaAzul") ||
        Id==TEXT("M_PortaCedro") || Id==TEXT("M_Casca") || Id==TEXT("M_Coqueiro") ||
        Id==TEXT("M_CaixaClara") || Id==TEXT("M_CaixaVerde") || Id==TEXT("M_CaixaGasta"))
        return EHFSurface::Wood;
    if (Id==TEXT("M_Limo") || Id==TEXT("M_Areia")) return EHFSurface::Earth;
    if (Id==TEXT("M_Ferro") || Id==TEXT("M_Ferrugem") || Id==TEXT("M_Lata") ||
        Id==TEXT("M_Cromo") || Id==TEXT("M_Cinta") || Id==TEXT("M_Rebite") ||
        Id==TEXT("M_Ouro") || Id==TEXT("M_Alvo") || Id==TEXT("M_Giz")) return EHFSurface::Metal;
    if (Id==TEXT("M_Jade") || Id==TEXT("M_Verde") || Id==TEXT("M_Carmim") ||
        Id==TEXT("M_Mata") || Id==TEXT("M_Oliva") || Id==TEXT("M_Musgo") ||
        Id==TEXT("M_Lima") || Id==TEXT("M_Petala") || Id==TEXT("M_Flor") ||
        Id==TEXT("M_Bot_Jade") || Id==TEXT("M_Bot_Lima") || Id==TEXT("M_Bot_Verde") ||
        Id==TEXT("M_Bot_Oliva") || Id==TEXT("M_Bot_Mata") || Id==TEXT("M_Bot_Musgo") ||
        Id==TEXT("M_Bot_Telha") || Id==TEXT("M_Bot_Ocre")) return EHFSurface::Leaf;
    return EHFSurface::Stone;
}

void AHFImpacts::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode()==NM_DedicatedServer) return;
    Attenuation=NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bSpatialize=true;
    Attenuation->Attenuation.bAttenuate=true;
    Attenuation->Attenuation.AttenuationShapeExtents=FVector(320,0,0);
    Attenuation->Attenuation.FalloffDistance=11000.f;

    Crater=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFCrater.M_HFCrater"));
    auto* Chip=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFChip.M_HFChip"));
    auto* Mark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFMark.M_HFMark"));
    auto* Haze=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFMist.M_HFMist"));
    for (const auto& Style : HFImpact::Styles)
    {
        UMaterialInterface* Material=Style.Shape<0 ? Chip : (Style.Shape<2 ? Mark : Haze);
        auto* Part=NewObject<UInstancedStaticMeshComponent>(this);
        Part->SetupAttachment(GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetStaticMesh(Style.Shape<0 ? Cube.Get() : Plane.Get());
        if (Material)
        {
            auto* Paint=UMaterialInstanceDynamic::Create(Material,this);
            Paint->SetVectorParameterValue(TEXT("ImpactTint"),Style.Tint);
            Paint->SetScalarParameterValue(TEXT("ImpactGlow"),Style.Glow);
            if (Style.Shape>=0) Paint->SetScalarParameterValue(TEXT("ImpactShape"),Style.Shape);
            Part->SetMaterial(0,Paint);
        }
        Part->SetVisibility(false);
        Part->RegisterComponent();
        Batches.Add(Part);
        auto& Pool=Pools.AddDefaulted_GetRef();
        Pool.Slots.SetNum(Style.Capacity);
        Pool.Transforms.Init(HFImpact::Hidden,Style.Capacity);
        Part->AddInstances(Pool.Transforms,false,false,false);
    }
}

void AHFImpacts::Clear()
{
    for (auto& Scar : Scars) if (Scar.IsValid()) Scar->DestroyComponent();
    Scars.Reset();
    for (int32 I=0; I<Pools.Num(); ++I)
    {
        auto& Pool=Pools[I];
        if (!Pool.bActive) continue;
        for (auto& Slot : Pool.Slots) Slot.Lifetime=0;
        for (auto& Pose : Pool.Transforms) Pose=HFImpact::Hidden;
        Batches[I]->SetVisibility(false);
        Pool.bActive=false;
    }
    SetActorTickEnabled(false);
}

FHFFragment& AHFImpacts::Allocate(int32 Brush,float Lifetime,float Size)
{
    auto& Pool=Pools[Brush];
    auto& Piece=Pool.Slots[Pool.Next];
    Pool.Next=(Pool.Next+1)%Pool.Slots.Num();
    Pool.bActive=true;
    Piece=FHFFragment{};
    Piece.Lifetime=Lifetime;
    Piece.Size=Size;
    Piece.Twist=Variation.FRandRange(0.f,2.f*UE_PI);
    return Piece;
}

bool AHFImpacts::MarkWall(const FHitResult& Hit)
{
    if (!Crater) return false;
    constexpr int32 Limit=128;
    float Radius=Variation.FRandRange(4.9f,6.3f);
    for (int32 I=0; I<Scars.Num(); ++I)
    {
        auto* Existing=Scars[I].Get();
        if (Existing && Existing->GetAttachParent()==Hit.GetComponent() &&
            FVector::DistSquared(Hit.ImpactPoint,Existing->GetComponentLocation())<.49)
        {
            // Chipping the same spot expands its rim without leaving two
            // coplanar marks flickering on top of each other.
            Radius=FMath::Min(9.f,static_cast<float>(Existing->DecalSize.Y)*1.23f);
            Existing->DestroyComponent();
            Scars.RemoveAt(I);
            break;
        }
    }
    FRotator Face=(-Hit.ImpactNormal).Rotation();
    Face.Roll=Variation.FRandRange(0.f,360.f);
    auto* Scar=UGameplayStatics::SpawnDecalAttached(Crater,FVector(.34,Radius,Radius),
        Hit.GetComponent(),NAME_None,Hit.ImpactPoint,Face,EAttachLocation::KeepWorldPosition,0.f);
    if (!Scar) return false;
    Scar->SetFadeScreenSize(.0001f);
    if (Scars.Num()>=Limit)
    {
        if (Scars[0].IsValid()) Scars[0]->DestroyComponent();
        Scars.RemoveAt(0);
    }
    Scars.Add(Scar);
    return true;
}

void AHFImpacts::Strike(const FHitResult& Hit,bool bTarget,bool bRaining)
{
    using namespace HFImpact;
    if (Pools.IsEmpty() || !Hit.GetComponent()) return;
    EHFSurface Material=bTarget ? EHFSurface::Metal : SurfaceAt(Hit);
    const FVector N=Hit.ImpactNormal;
    auto* Truck=Cast<AHFPickup>(Hit.GetActor());
    const bool bBroken=Truck && Truck->DamagePart(Hit,Material,Attenuation);
    const bool bCrater=Material==EHFSurface::Stone && FMath::Abs(N.Z)<.62 && MarkWall(Hit);
    if (Material==EHFSurface::Street) Material=bRaining ? EHFSurface::Water : EHFSurface::Stone;
    if (Material==EHFSurface::Roof) Material=EHFSurface::Stone;
    const int32 Brush=static_cast<int32>(Material);
    const FVector Contact=Hit.ImpactPoint+N*.19;
    constexpr float Levels[]={.43f,.71f,.79f,.62f,.54f,.58f,.52f,.41f,.41f};
    static_assert(UE_ARRAY_COUNT(Levels)==UE_ARRAY_COUNT(Sounds));
    if (!bBroken) HFAudio::Play(this,Sounds[Brush],bTarget ? .36f : Levels[Brush],Variation.FRandRange(.945f,1.055f),
                  &Contact,Attenuation);

    // Store marks in component space. They follow a door when it swings open.
    if (!bTarget && !bBroken && !bCrater && Brush!=Leaf && Brush!=Cloth && !(Truck && Brush==Rubber))
    {
        const int32 Pattern=Brush==Shard ? Crack : Brush==Drop ? Ripple : Pit;
        const float Diameter=Brush==Shard ? 22.f : Brush==Drop ? 46.f : Variation.FRandRange(3.2f,5.6f);
        auto& Scar=Allocate(Pattern,Brush==Drop ? .46f : 23.f,Diameter);
        Scar.Anchor=Hit.GetComponent();
        const FTransform& Basis=Hit.GetComponent()->GetComponentTransform();
        Scar.Origin=Basis.InverseTransformPosition(Contact);
        Scar.Direction=Basis.InverseTransformVectorNoScale(N);
    }

    FVector U,V;
    N.FindBestAxisVectors(U,V);
    const bool bShower=bBroken && Brush==Shard;
    const bool bPane=bShower && Hit.GetComponent()->Bounds.SphereRadius>35.;
    const int32 Pieces=bShower ? (bPane ? 68 : 18) : Brush==Spark ? 13 : Brush==Drop ? 16 : Brush==Leaf ? 5 : 9;
    for (int32 I=0; I<Pieces; ++I)
    {
        const float Angle=Variation.FRandRange(0.f,2.f*UE_PI);
        const FVector Side=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
        const float Speed=Brush==Spark ? 530.f : Brush==Drop ? 248.f : Brush==Leaf ? 126.f : 189.f;
        const float Time=Brush==Spark ? .18f : Brush==Leaf ? .74f : .42f;
        auto& Shardlet=Allocate(Brush,Time*Variation.FRandRange(.61f,1.24f),Variation.FRandRange(.63f,1.39f));
        Shardlet.Origin=Contact+N*.6;
        Shardlet.Direction=Speed*(N*Variation.FRandRange(.28f,1.f)+Side*Variation.FRandRange(.22f,.89f));
        if (bShower)
        {
            Shardlet.Size*=bPane ? Variation.FRandRange(1.1f,2.9f) : 1.07f;
            Shardlet.Lifetime=Variation.FRandRange(.39f,.67f);
            const FVector Incident=(Hit.TraceEnd-Hit.TraceStart).GetSafeNormal();
            const float Depth=Variation.FRandRange(-.56f,1.f);
            Shardlet.Direction=Incident*Speed*Depth+Side*Variation.FRandRange(55.f,239.f);
            Shardlet.Direction.Z+=72.f;
        }
        if (Brush==Spark)
        {
            const FVector Incident=(Hit.TraceEnd-Hit.TraceStart).GetSafeNormal();
            Shardlet.Direction+=Incident.MirrorByVector(N)*210.f;
        }
        if (N.Z>.65)
        {
            // End ballistic chips at their first return to the contact plane.
            const float Gravity=Brush==Leaf || Brush==Fibre ? 287.f : 980.f;
            const float Flight=static_cast<float>(2.*FVector::DotProduct(Shardlet.Direction,N)/(Gravity*N.Z));
            Shardlet.Lifetime=FMath::Min(Shardlet.Lifetime,Flight);
        }
    }
    if (Brush==Stone || Brush==Earth || Brush==Splinter || Brush==Drop || Brush==Fibre)
    {
        const int32 Cloud=Brush==Drop ? Mist : Brush==Earth || Brush==Splinter ? Soil : Dust;
        for (int32 I=0; I<4; ++I)
        {
            auto& Puff=Allocate(Cloud,Variation.FRandRange(.22f,.53f),Variation.FRandRange(19.f,39.f));
            Puff.Origin=Contact+N*3.;
            Puff.Direction=N*Variation.FRandRange(18.f,43.f)+U*Variation.FRandRange(-16.f,16.f)
                          +V*Variation.FRandRange(-13.f,13.f)+FVector(0,0,12);
        }
    }
    SetActorTickEnabled(true);
}

void AHFImpacts::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    using namespace HFImpact;
    const auto* Listener=UGameplayStatics::GetPlayerPawn(this,0);
    const FVector Eye=Listener ? Listener->GetPawnViewLocation() : FVector::ZeroVector;
    bool bAny=false;
    for (int32 I=0; I<Pools.Num(); ++I)
    {
        auto& Pool=Pools[I];
        if (!Pool.bActive) continue;
        Pool.bActive=false;
        bool bDirty=false;
        for (int32 K=0; K<Pool.Slots.Num(); ++K)
        {
            auto& Piece=Pool.Slots[K];
            if (Piece.Lifetime<=0) continue;
            auto& Pose=Pool.Transforms[K];
            const float T=Piece.Age;
            if (T>=Piece.Lifetime || (I>=Pit && !Piece.Anchor.IsValid()))
            {
                Piece.Lifetime=0;
                Pose=Hidden;
                bDirty=true;
                continue;
            }
            Pool.bActive=true;
            Piece.Age+=DeltaSeconds;
            const float Phase=T/Piece.Lifetime;
            FVector Position=Piece.Origin;
            FVector Axis=Piece.Direction;
            float Size=Piece.Size;
            float Spin=Piece.Twist;
            if (I>=Pit)
            {
                const auto& Basis=Piece.Anchor->GetComponentTransform();
                Position=Basis.TransformPosition(Piece.Origin);
                if (I!=Ripple && T>0 && Phase<.93f && Pose.GetLocation().Equals(Position,.001)) continue;
                Axis=Basis.TransformVectorNoScale(Axis);
                Size*=I==Ripple ? .14f+.86f*Phase : 1.f-FMath::SmoothStep(.93f,1.f,Phase);
            }
            else if (I>=Dust)
            {
                Position+=Piece.Direction*T;
                Axis=(Eye-Position).GetSafeNormal();
                Size*=(.36f+1.4f*Phase)*(1.f-FMath::SmoothStep(.45f,1.f,Phase));
            }
            else
            {
                const float Gravity=I==Leaf || I==Fibre ? 287.f : 980.f;
                Position+=Piece.Direction*T-FVector(0,0,.5f*Gravity*T*T);
                Axis=(Piece.Direction-FVector(0,0,Gravity*T)).GetSafeNormal();
                if (I!=Spark && I!=Drop)
                {
                    Axis=FQuat(FVector::RightVector,Spin+T*17.f).RotateVector(Axis);
                    Spin+=T*21.f;
                }
                Size*=1.f-FMath::SmoothStep(.49f,1.f,Phase);
            }
            const FQuat Orientation=FQuat::FindBetweenNormals(FVector::UpVector,Axis)*
                                    FQuat(FVector::UpVector,Spin);
            Pose=FTransform(Orientation,Position,Styles[I].Scale*(Size*.01f));
            bDirty=true;
        }
        if (bDirty) Batches[I]->BatchUpdateInstancesTransforms(0,Pool.Transforms,false,true,true);
        Batches[I]->SetVisibility(Pool.bActive);
        bAny|=Pool.bActive;
    }
    if (!bAny) SetActorTickEnabled(false);
}
