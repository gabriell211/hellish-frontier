#include "HFWeather.h"
#include "HFAudio.h"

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

FString AHFWeather::Describe() const
{
    static const TCHAR* Modes[] = {
        TEXT("Nublado"),TEXT("Dia"),TEXT("Entardecer"),TEXT("Noite"),
        TEXT("Neblina"),TEXT("Tempestade"),TEXT("Ciclo automático")
    };
    return FString(Modes[SkyMode]) + ((bRaining && SkyMode!=5) ? TEXT(" + chuva") : TEXT(""));
}

void AHFWeather::ToggleRain()
{
    if (!bPrepared) PrepareSurfaces();
    bRaining = !bRaining;
    if (SkyMode==5) SkyMode=0;
    Lightning = ThunderLeft = 0.f;
    if (bRaining && Paths.IsEmpty()) PrepareRain();
    UpdateAtmosphere();
    SetActorTickEnabled(true);
}

void AHFWeather::NextSky()
{
    if (!bPrepared) PrepareSurfaces();
    SkyMode=(SkyMode+1)%7;
    bRaining = SkyMode==5;
    Cycle = Lightning = ThunderLeft = 0.f;
    NextBolt = 2.2f;
    if (bRaining && Paths.IsEmpty()) PrepareRain();
    UpdateAtmosphere();
    SetActorTickEnabled(true);
}

void AHFWeather::ChangeStage(int32 Stage)
{
    if (Stage==Area) return;
    Area=Stage;
    Rain->ClearInstances();
    Paths.Reset();
    Poses.Reset();
    Splashes.Reset();
    NextSplash=0;
    if (bRaining) PrepareRain();
    if (bPrepared) UpdateAtmosphere();
}

void AHFWeather::PrepareSurfaces()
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
                if (Parent->GetFName()==TEXT("M_Vista_Panorama")) Skyline=Instance;
            }
            Part->SetMaterial(Slot,Instance);
        }
    }
}

void AHFWeather::PrepareRain()
{
    if (Area==6) return; // fully sheltered workshop
    UWorld* World=GetWorld();
    auto* Material = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_Rain.M_Rain"));
    if (!Material || !Rain->GetStaticMesh())
    {
        UE_LOG(LogTemp,Warning,TEXT("Serra: falta o material de chuva ou a malha básica."));
        return;
    }
    if (!Water) Water = Rain->CreateDynamicMaterialInstance(0,Material);
    if (!Water) return;

    // Trace once from open sky down the actual wind vector. The furthest point
    // of each streak stops at its roof, truck, wall or street, even under eaves.
    // The firing lane extends past 100 metres. Other zones fit in 50 metres.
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
    const bool bRange = Area==1 || Area==4;
    const float FarEdge = bRange ? 11000.f : (Area==3 ? 5600.f : 3550.f);
    const int32 Count = bRange ? 7200 : 4200;
    constexpr int32 BeadCount = 2304;
    Paths.Reserve(Count);
    Poses.Reserve(Count+BeadCount);
    FRandomStream Stream(9084);
    const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector,-FallDirection);
    for (int32 Index=0; Index<Count; ++Index)
    {
        const FVector Roof(Stream.FRandRange(-800.f,FarEdge),Stream.FRandRange(-965.f,725.f),1250.);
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
    // The sun, soft fill and HDR horizon follow the same daylight curve.
    const bool bCycle=SkyMode==6;
    const float Solar=bCycle ? FMath::Cos(Cycle) : 1.f;
    const float Day=bCycle ? FMath::SmoothStep(-.18f,.31f,Solar) : (SkyMode==3 ? 0.f : 1.f);
    const float Gold=bCycle ? FMath::Max(0.f,1.f-FMath::Abs(Solar)*3.f) : (SkyMode==2 ? 1.f : 0.f);
    const float Clear=(bCycle || SkyMode==1 || SkyMode==2 || SkyMode==3) ? 1.f-Strength : 0.f;
    const float Panorama=bCycle ? Gold*Clear : Clear;
    const float Mist=SkyMode==4 ? 1.f : 0.f;
    const float Flash=Lightning*Lightning;
    const float SunPower = (75.f + Day*(9425.f+Clear*11500.f))*(1.f-.71f*Strength)
        *(1.f-.73f*Gold)*(1.f-.84f*Mist);
    const FLinearColor Tint(.48f+.52f*Day,.595f+.367f*Day-.39f*Gold,.895f-.63f*Gold);
    if (Sun)
    {
        // Mantiqueira's disc sits at yaw -11.70°, elevation +22.55°. The
        // directional light points from the disc into the scene. Use the
        // panorama blend so shadows stay aligned as the sky clears.
        constexpr float SunsetYaw=180.f-11.70f;
        const float Altitude=FMath::Lerp(bCycle ? 13.f+48.f*FMath::Abs(Solar) : 47.f,22.55f,Panorama);
        const float RayYaw=FMath::Lerp(bCycle ? SunsetYaw+78.f*Solar : 153.f,SunsetYaw,Panorama);
        Sun->SetWorldRotation(FRotator(-Altitude,RayYaw,0));
        Sun->SetIntensity(SunPower+Flash*15600.f);
        Sun->SetLightSourceAngle(5.f+7.f*Strength+4.f*Mist);
        Sun->SetLightColor(Tint*(1.f-.43f*Strength)+FLinearColor(.28f,.38f,.49f)*Strength);
    }
    if (Skylight) Skylight->SetIntensity((1.62f-.44f*Strength)*(.42f+.58f*Day));
    if (Fog)
    {
        Fog->SetFogDensity(.018f+.039f*Strength+.102f*Mist);
        Fog->SetStartDistance(850.f-690.f*Strength-750.f*Mist+690.f*Mist*Strength);
    }
    if (Skyline)
    {
        Skyline->SetScalarParameterValue(TEXT("ClearSky"),Panorama);
        Skyline->SetVectorParameterValue(TEXT("SkyTint"),
            FLinearColor(.39f+.61f*Day, .51f+.49f*Day-.38f*Gold, 1.f-.66f*Gold)
            *((.012f+.988f*Day)*(1.f-.53f*Gold)+1.7f*Flash));
    }
    for (UMaterialInstanceDynamic* Surface : Surfaces)
        Surface->SetScalarParameterValue(RainStrength,Strength);
    if (Water)
    {
        Water->SetScalarParameterValue(RainStrength,Strength);
        Rain->SetVisibility(Strength>0.f && Area!=6);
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
        if (const APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(),0); Player && (Area==0 || Area==5))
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
    Ambience->SetVolumeMultiplier(Strength*(Area==6 ? .22f : .87f));
    if (bStarting) Ambience->Play();
}

void AHFWeather::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Previous = Strength;
    Strength = FMath::FInterpConstantTo(Strength,bRaining ? 1.f : 0.f,DeltaSeconds,.63f);
    if (SkyMode==6) Cycle=FMath::Fmod(Cycle+DeltaSeconds*2.f*UE_PI/120.f,2.f*UE_PI);
    const float OldFlash=Lightning;
    if (SkyMode==5)
    {
        // One short light pulse, then thunder delayed by distance.
        Lightning=FMath::Max(0.f,Lightning-DeltaSeconds*3.9f);
        NextBolt-=DeltaSeconds;
        if (NextBolt<=0.f)
        {
            Lightning=1.f;
            NextBolt=SprayRandom.FRandRange(8.f,15.f);
            ThunderLeft=SprayRandom.FRandRange(.82f,2.3f);
        }
        if (ThunderLeft>0.f && (ThunderLeft-=DeltaSeconds)<=0.f)
            HFAudio::Play(this,HFAudio::ECue::Thunder,Area==6 ? .26f : .54f);
    }
    if (Previous!=Strength || SkyMode==6 || OldFlash!=Lightning) UpdateAtmosphere();
    if (Strength>0.f || StreamedRain) UpdateRainSound();
    if (!bRaining && Strength == 0.f)
    {
        if (Previous>0.f)
        {
            for (int32 Index=0; Index<Splashes.Num(); ++Index)
            {
                Splashes[Index].Lifetime = 0.f;
                Poses[Paths.Num()+Index] = HiddenBead;
            }
        }
        if (SkyMode!=6) SetActorTickEnabled(false);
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
