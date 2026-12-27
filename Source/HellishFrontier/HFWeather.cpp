#include "HFWeather.h"

#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FVector FallDirection = FVector(0.074, 0.115, -1.).GetSafeNormal();
    const FName RainStrength(TEXT("RainStrength"));
    const FTransform HiddenBead(FQuat::Identity,FVector(0,0,-200),FVector(.001));
}

AHFWeather::AHFWeather()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Rain = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RainStreaks"));
    SetRootComponent(Rain);
    Rain->SetMobility(EComponentMobility::Movable);
    Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rain->SetGenerateOverlapEvents(false);
    Rain->SetCanEverAffectNavigation(false);
    Rain->SetCastShadow(false);
    Rain->SetVisibility(false);
    Ambience = CreateDefaultSubobject<UAudioComponent>(TEXT("RainSound"));
    Ambience->SetupAttachment(Rain);
    Ambience->SetAutoActivate(false);
    Ambience->bAllowSpatialization = false;
    // One shared, centimetre-scaled primitive, no physics bodies or particle plugin.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Rain->SetStaticMesh(Cube.Object);
}

void AHFWeather::SetAtmosphere(UDirectionalLightComponent* Key,
    USkyLightComponent* Sky, UExponentialHeightFogComponent* Mist)
{
    Sun = Key;
    Skylight = Sky;
    Fog = Mist;
}

void AHFWeather::ToggleRain()
{
    if (!bPrepared) PrepareRain();
    bRaining = !bRaining;
    SetActorTickEnabled(true);
}

void AHFWeather::PrepareRain()
{
    bPrepared = true;
    UWorld* World = GetWorld();
    TArray<AActor*> Outdoors;
    UGameplayStatics::GetAllActorsWithTag(World,TEXT("HFOutdoor"),Outdoors);
    TMap<UMaterialInterface*,UMaterialInstanceDynamic*> Shared;
    for (AActor* Actor : Outdoors)
    {
        UStaticMeshComponent* Part = Actor->FindComponentByClass<UStaticMeshComponent>();
        if (!Part) continue;
        for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
        {
            UMaterialInterface* Parent = Part->GetMaterial(Slot);
            if (!Parent) continue;
            // Leave the emissive bulbs, windshield and any pre-weather asset
            // untouched when its master material has no weather parameter.
            float DefaultAmount = 0.f;
            if (!Parent->GetScalarParameterValue(FMaterialParameterInfo(RainStrength),DefaultAmount))
                continue;
            UMaterialInstanceDynamic*& Instance = Shared.FindOrAdd(Parent);
            if (!Instance)
            {
                Instance = UMaterialInstanceDynamic::Create(Parent,this);
                if (!Instance) continue;
                Surfaces.Add(Instance);
            }
            Part->SetMaterial(Slot,Instance);
        }
    }
    auto* Material = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V02/M_Rain.M_Rain"));
    if (!Material || !Rain->GetStaticMesh())
    {
        UE_LOG(LogTemp,Warning,TEXT("Serra: falta o material de chuva ou a malha básica."));
        return;
    }
    Water = Rain->CreateDynamicMaterialInstance(0,Material);
    if (!Water) return;

    // Trace once from open sky down the actual wind vector. The furthest point
    // of each streak stops at its roof, truck, wall or street, even under eaves.
    // Static scenery spans X=-578..3440, Y=-510..510 in UE centimetres.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HFRainCover),true);
    if (APawn* Player = UGameplayStatics::GetPlayerPawn(World,0)) Query.AddIgnoredActor(Player);
    // Targets and stands can disappear midway through a run. Only trace
    // against permanent geometry when caching the impact positions.
    for (FName Tag : {FName(TEXT("HFPlate")), FName(TEXT("HFStands"))})
    {
        TArray<AActor*> Temporary;
        UGameplayStatics::GetAllActorsWithTag(World,Tag,Temporary);
        for (AActor* Actor : Temporary) Query.AddIgnoredActor(Actor);
    }
    constexpr int32 Count = 4200;
    constexpr int32 BeadCount = 2304;
    Paths.Reserve(Count);
    Poses.Reserve(Count+BeadCount);
    FRandomStream Stream(9084);
    const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector,-FallDirection);
    for (int32 Index=0; Index<Count; ++Index)
    {
        const FVector Roof(Stream.FRandRange(-800.f,3550.f),Stream.FRandRange(-820.f,585.f),1250.);
        // Continue below Z=0 because the road surface is a millimetre lower.
        const FVector Floor = Roof - FallDirection * ((Roof.Z + 12.) / FallDirection.Z);
        FHitResult Impact;
        const bool bCovered = World->LineTraceSingleByChannel(Impact,Roof,Floor,ECC_Visibility,Query);
        const float Length = Stream.FRandRange(12.f,28.f);
        const float Travel = (bCovered ? Impact.Distance : static_cast<float>((Floor-Roof).Size())) - Length;
        if (Travel < 25.f) continue;

        const float Width = Stream.FRandRange(.22f,.44f);
        const float Distance = Stream.FRandRange(0.f,Travel);
        const FVector Head = Roof + FallDirection*(Length*.5f);
        const FVector Contact = bCovered ? Impact.ImpactPoint : Floor;
        const FVector Normal = bCovered ? Impact.ImpactNormal : FVector::ZeroVector;
        Paths.Add(FHFRainPath{Head,Contact,Normal,Distance,Travel,Stream.FRandRange(690.f,995.f)});
        Poses.Emplace(Rotation,Head+FallDirection*Distance,FVector(Width,Width,Length)*.01);
    }
    // The same translucent primitive and instance buffer also hold a bounded
    // ring of impact beads. No additional component or per-frame allocation.
    Splashes.SetNum(BeadCount);
    for (int32 Index=0; Index<BeadCount; ++Index) Poses.Add(HiddenBead);
    Rain->AddInstances(Poses,false,false,false);
}

void AHFWeather::Spray(const FHFRainPath& Path, float AgeAtStart, float Gravity)
{
    if (Path.Normal.IsNearlyZero()) return;
    FVector U, V;
    Path.Normal.FindBestAxisVectors(U,V);
    const float Angle = SprayRandom.FRandRange(0.f,2.f*UE_PI);
    const FVector Side = U*FMath::Cos(Angle) + V*FMath::Sin(Angle);
    for (int32 Sign : {-1,1})
    {
        const float Bounce = Path.Speed*SprayRandom.FRandRange(.071f,.117f);
        const float Lateral = Sign*SprayRandom.FRandRange(28.f,62.f);
        FHFSplash& Bead = Splashes[NextSplash];
        NextSplash = (NextSplash+1)%Splashes.Num();
        Bead.Origin = Path.Contact + Path.Normal*.32;
        Bead.Velocity = Path.Normal*Bounce + Side*Lateral;
        Bead.Age = AgeAtStart;
        Bead.Width = SprayRandom.FRandRange(.47f,.87f);
        // End at the local contact plane or let the mist dissipate first
        // for steeply tilted surfaces. All lengths and velocities use cm.
        const float Deceleration = -Gravity*static_cast<float>(Path.Normal.Z);
        Bead.Lifetime = Deceleration>1.f ? FMath::Min(.225f,2.f*Bounce/Deceleration) : .13f;
    }
}

void AHFWeather::UpdateSplashes(float DeltaSeconds, float Gravity)
{
    for (int32 Index=0; Index<Splashes.Num(); ++Index)
    {
        FHFSplash& Bead = Splashes[Index];
        if (Bead.Lifetime<=0.f) continue;
        FTransform& Pose = Poses[Paths.Num()+Index];
        Bead.Age += DeltaSeconds;
        if (Bead.Age>=Bead.Lifetime)
        {
            Bead.Lifetime=0.f;
            Pose=HiddenBead;
            continue;
        }
        const float T = FMath::Max(0.f,Bead.Age);
        const FVector Velocity = Bead.Velocity + FVector(0,0,Gravity*T);
        const FVector Position = Bead.Origin + Bead.Velocity*T + FVector(0,0,.5f*Gravity*T*T);
        const float Width = Bead.Width*(1.f-.75f*T/Bead.Lifetime);
        const float Length = Width*(1.f+.014f*static_cast<float>(Velocity.Size()));
        Pose = FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Velocity.GetSafeNormal()),
            Position,FVector(Width,Width,Length)*.01);
    }
}

void AHFWeather::UpdateAtmosphere()
{
    // Zero strength is the original scene just after a shower.
    if (Sun)
    {
        Sun->SetIntensity(FMath::Lerp(9500.f,2900.f,Strength));
        Sun->SetLightSourceAngle(FMath::Lerp(5.f,12.f,Strength));
        Sun->SetLightColor(FLinearColor(1.f-.23f*Strength,.962f-.096f*Strength,
            .895f+.105f*Strength));
    }
    if (Skylight) Skylight->SetIntensity(FMath::Lerp(1.62f,1.18f,Strength));
    if (Fog)
    {
        Fog->SetFogDensity(FMath::Lerp(.018f,.054f,Strength));
        Fog->SetStartDistance(FMath::Lerp(850.f,160.f,Strength));
    }
    for (UMaterialInstanceDynamic* Surface : Surfaces)
        Surface->SetScalarParameterValue(RainStrength,Strength);
    if (Water)
    {
        Water->SetScalarParameterValue(RainStrength,Strength);
        Rain->SetVisibility(Strength>0.f);
    }
}

void AHFWeather::UpdateRainSound()
{
    if (GetNetMode()==NM_DedicatedServer) return;
    if (Strength<=0.f)
    {
        Ambience->Stop();
        Ambience->SetSound(nullptr);
        StreamedRain = nullptr;
        return;
    }
    const bool bStarting = !StreamedRain;
    if (bStarting)
    {
        StreamedRain = NewObject<USoundWaveProcedural>(this);
        StreamedRain->SetSampleRate(FHFRainAudio::SampleRate);
        StreamedRain->NumChannels = FHFRainAudio::Channels;
        StreamedRain->Duration = INDEFINITELY_LOOPING_DURATION;
        StreamedRain->bLooping = false;
        Ambience->SetSound(StreamedRain);
    }

    // Keep 100–200 ms buffered. Compute distance and stereo direction once
    // per refill. The stream itself smooths the listener's motion.
    constexpr int32 Frames = FHFRainAudio::BlockFrames;
    constexpr int32 Samples = Frames*FHFRainAudio::Channels;
    constexpr int32 Bytes = Samples*sizeof(int16);
    const int32 Available = StreamedRain->GetAvailableAudioByteCount();
    if (Available<Bytes)
    {
        float NearHood = 0.f, Pan = 0.f;
        if (const APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(),0))
        {
            const FVector Direction = FVector(940.,-334.,110.) - Player->GetPawnViewLocation();
            NearHood = 1.f - FMath::SmoothStep(90.f,490.f,static_cast<float>(Direction.Size()));
            Pan = static_cast<float>(FVector::DotProduct(Direction.GetSafeNormal2D(),
                Player->GetActorRightVector()));
        }
        int16 Block[Samples];
        const int32 Count = Available == 0 ? 2 : 1;
        for (int32 I=0; I<Count; ++I)
        {
            Sound.Render(Block,Frames,NearHood,Pan);
            StreamedRain->QueueAudio(reinterpret_cast<uint8*>(Block),Bytes);
        }
    }
    Ambience->SetVolumeMultiplier(Strength*.87f);
    if (bStarting) Ambience->Play();
}

void AHFWeather::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Previous = Strength;
    Strength = FMath::FInterpConstantTo(Strength,bRaining ? 1.f : 0.f,DeltaSeconds,.63f);
    if (Previous != Strength) UpdateAtmosphere();
    UpdateRainSound();
    if (!bRaining && Strength == 0.f)
    {
        for (int32 Index=0; Index<Splashes.Num(); ++Index)
        {
            Splashes[Index].Lifetime = 0.f;
            Poses[Paths.Num()+Index] = HiddenBead;
        }
        SetActorTickEnabled(false);
        return;
    }

    const float Gravity = GetWorld()->GetGravityZ();
    for (int32 Index=0; Index<Paths.Num(); ++Index)
    {
        FHFRainPath& Path = Paths[Index];
        Path.Distance += Path.Speed*DeltaSeconds;
        if (Path.Distance>=Path.Travel)
        {
            Path.Distance = FMath::Fmod(Path.Distance,Path.Travel);
            // A drop may have landed partway through this frame. Preserve
            // the elapsed portion so that even slow frames show the right arc.
            const float SinceImpact = Path.Distance/Path.Speed;
            if (SinceImpact<.225f) Spray(Path,SinceImpact-DeltaSeconds,Gravity);
        }
        Poses[Index].SetLocation(Path.Start+FallDirection*Path.Distance);
    }
    UpdateSplashes(DeltaSeconds,Gravity);
    if (!Poses.IsEmpty()) Rain->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}
