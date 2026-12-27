#include "HFWeather.h"
#include "HFAudio.h"
#include "HFImpacts.h"
#include "HFVehicle.h"
#include "HFCampus.h"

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

    // Roof and pavement traces stay cached. Near the truck, recheck the last
    // two metres just before arrival so drops follow the sinking hood and a
    // broken window no longer splashes in empty space.
    void CheckTruck(UWorld* World,FHFRainPath& Path,double HalfLength)
    {
        if (Path.Contact.Z>200. || FMath::Abs(Path.Contact.X-HFVehicle::Y*100.)>270. ||
            FMath::Abs(Path.Contact.Y-HFVehicle::X*100.)>160.) return;
        const FVector Top=Path.Start+FallDirection*((205.-Path.Start.Z)/FallDirection.Z);
        const FVector Floor=Path.Start+FallDirection*((-12.-Path.Start.Z)/FallDirection.Z);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(HFTruckRain),true);
        Query.bReturnFaceIndex=true;
        FHitResult Hit;
        for (int32 Attempt=0; Attempt<4; ++Attempt)
        {
            if (!World->LineTraceSingleByChannel(Hit,Top,Floor,ECC_Visibility,Query)) break;
            if (Hit.GetActor() && (Hit.GetActor()->ActorHasTag(TEXT("HFPlate")) ||
                                   Hit.GetActor()->ActorHasTag(TEXT("HFStands"))))
            {
                Query.AddIgnoredActor(Hit.GetActor());
                continue;
            }
            Path.Contact=Hit.ImpactPoint;
            Path.Normal=Hit.ImpactNormal;
            Path.Travel=static_cast<float>(FVector::Dist(Path.Start,Path.Contact)-HalfLength);
            Path.Surface=AHFImpacts::SurfaceAt(Hit);
            return;
        }
        Path.Contact=Floor;
        Path.Normal=FVector::ZeroVector;
        Path.Travel=static_cast<float>(FVector::Dist(Path.Start,Floor)-HalfLength);
        Path.Surface=EHFSurface::Stone;
    }

    // Follow the downhill tangent to a discontinuity. Refine the rim rather
    // than spawning drips under arbitrary points in a solid roof or branch.
    bool TraceDrip(UWorld* World,const FCollisionQueryParams& Query,const FHFRainPath& Source,
                   FRandomStream& Stream,FHFDrip& Out)
    {
        const bool bTile=Source.Surface==EHFSurface::Roof;
        const FVector Up=FVector::UpVector;
        FVector Downhill=Source.Normal.GetSafeNormal2D();
        if (Downhill.IsNearlyZero())
            Downhill=FRotator(0,Stream.FRandRange(-180.f,180.f),0).Vector();
        const double Step=bTile ? 29. : 5.5;
        const double Gap=bTile ? 39. : 10.;
        FVector Rim=Source.Contact;
        const auto Probe=[&](const FVector& P,FHitResult& Result)
        {
            return World->LineTraceSingleByChannel(Result,P+Up*9.,P-Up*Gap,ECC_Visibility,Query);
        };
        for (int32 I=0; I<5; ++I)
        {
            FVector Beyond=Rim+Downhill*Step;
            FHitResult Next;
            if (Probe(Beyond,Next))
            {
                if (Next.ImpactPoint.Z>Rim.Z+3.) return false;
                Rim=Next.ImpactPoint;
                continue;
            }
            for (int32 J=0; J<4; ++J)
            {
                const FVector Mid(Rim.X*.5+Beyond.X*.5,Rim.Y*.5+Beyond.Y*.5,Rim.Z);
                if (Probe(Mid,Next)) Rim=Next.ImpactPoint;
                else Beyond=Mid;
            }
            const FVector Start(Beyond.X,Beyond.Y,Rim.Z-.38);
            FHitResult End;
            if (!World->LineTraceSingleByChannel(End,Start+Up*2.,FVector(Start.X,Start.Y,-12.),
                                                  ECC_Visibility,Query)) return false;
            const float Height=static_cast<float>(Start.Z-End.ImpactPoint.Z);
            if (Height<(bTile ? 44.f : 12.f)) return false;
            Out.Path={Start,End.ImpactPoint,End.ImpactNormal,0,Height,0,AHFImpacts::SurfaceAt(End)};
            Out.bEave=bTile;
            Out.Radius=bTile ? .64f : .43f;
            Out.Delay=Stream.FRandRange(.03f,bTile ? .61f : 1.36f);
            return true;
        }
        return false;
    }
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
    Rain->SetCullDistances(3200,5600);
    Rain->SetVisibility(false);
    Ambience = CreateDefaultSubobject<UAudioComponent>(TEXT("RainSound"));
    Ambience->SetupAttachment(Rain);
    Ambience->SetAutoActivate(false);
    Ambience->bAllowSpatialization = false;
    Eaves=CreateDefaultSubobject<UAudioComponent>(TEXT("EaveRain"));
    Leaves=CreateDefaultSubobject<UAudioComponent>(TEXT("CanopyRain"));
    for (auto* Layer : {Eaves.Get(),Leaves.Get()})
    {
        Layer->SetupAttachment(Rain);
        Layer->SetAutoActivate(false);
        // Smooth gain from the nearest wet edge instead of a jumping mono point.
        Layer->bAllowSpatialization=false;
    }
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
    // All sectors now share a world. Leave falling drops, eave drips and
    // ripples running across gates, including the view out of the armoury.
    LocalTimer=0.f;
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
        TInlineComponentArray<UStaticMeshComponent*> Parts(Actor);
        for (UStaticMeshComponent* Part : Parts)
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
    Query.bReturnFaceIndex=true;
    if (APawn* Player = UGameplayStatics::GetPlayerPawn(World,0)) Query.AddIgnoredActor(Player);
    // Targets and stands can disappear midway through a run. Only trace
    // against permanent geometry when caching the impact positions.
    for (FName Tag : {FName(TEXT("HFPlate")), FName(TEXT("HFStands"))})
    {
        TArray<AActor*> Temporary;
        UGameplayStatics::GetAllActorsWithTag(World,Tag,Temporary);
        for (AActor* Actor : Temporary) Query.AddIgnoredActor(Actor);
    }
    // Interleave strips so the first-contact and secondary drip budgets
    // are distributed over the entire campus, not all spent in the village.
    constexpr int32 Count=21*900;
    constexpr int32 BeadCount = 2304;
    Paths.Reserve(Count);
    constexpr int32 DripLimit=320;
    Poses.Reserve(Count+DripLimit+BeadCount);
    FRandomStream Stream(9084);
    const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector,-FallDirection);
    for (int32 Index=0; Index<Count; ++Index)
    {
        const int32 Lane=Index%21;
        const int32 Sector=Lane<4 ? 0 : Lane<7 ? 1 : Lane<9 ? 2 : Lane<11 ? 3 :
            Lane<14 ? 4 : Lane<17 ? 5 : 7;
        const bool bRange=Sector==1 || Sector==4;
        const bool bSquare=Sector==7;
        const float MinX=bSquare ? -81.f : Sector==5 ? -10.f : -8.5f;
        const float MaxX=bSquare ? 61.f : Sector==5 ? 10.f : 8.5f;
        const float MinY=bSquare ? -21.f : Sector==5 ? -14.f : -6.f;
        const float MaxY=bSquare ? -6.f : bRange ? 109.f : Sector==2 ? 15.f : Sector==5 ? 33.f : 36.f;
        // Choose the footprint on the street, then trace from upwind. The
        // arena strip also covers the roof of the workshop at its approach.
        const float GroundX=Stream.FRandRange(MinX,MaxX);
        const float GroundY=Stream.FRandRange(MinY,MaxY);
        const FVector Floor=HFCampus::Point(Sector,GroundX,GroundY,-.12f);
        const FVector Roof=Floor+FallDirection*((1250.-Floor.Z)/FallDirection.Z);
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
        EHFSurface Surface=bCovered ? AHFImpacts::SurfaceAt(Impact) : EHFSurface::Stone;
        // The covered firing line uses timber and steel instead of tiles.
        if (bRange && Contact.Z>350. && FMath::Abs(Contact.Y-HFCampus::Point(Sector).Y)<428. && Contact.X<400. &&
            (Surface==EHFSurface::Wood || Surface==EHFSurface::Metal)) Surface=EHFSurface::Roof;
        Paths.Add(FHFRainPath{Head,Contact,Normal,Distance,Travel,Stream.FRandRange(690.f,995.f),Surface});
        Poses.Emplace(Rotation,Head+FallDirection*Distance,FVector(Width,Width,Length)*.01);
    }
    // These secondary drops only need a short vertical trajectory. The search
    // has a hard startup budget and never runs during per-frame animation.
    int32 Probes=0;
    Drips.Reserve(DripLimit);
    for (const FHFRainPath& Path : Paths)
    {
        if (Path.Surface!=EHFSurface::Roof && Path.Surface!=EHFSurface::Leaf) continue;
        if (Path.Contact.Z<(Path.Surface==EHFSurface::Roof ? 180. : 25.) || Path.Normal.Z<.15) continue;
        if (++Probes>680 || Drips.Num()>=DripLimit) break;
        FHFDrip Drip;
        if (!TraceDrip(World,Query,Path,Stream,Drip)) continue;
        Drips.Add(Drip);
        Poses.Add(HiddenBead);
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
    const bool bLeaf=Path.Surface==EHFSurface::Leaf;
    const bool bTile=Path.Surface==EHFSurface::Roof;
    const FVector Runoff=bTile ? (Path.Normal*Path.Normal.Z-FVector::UpVector)*76. : FVector::ZeroVector;
    for (int32 Sign : {-1,1})
    {
        const float Bounce=Path.Speed*SprayRandom.FRandRange(.071f,.117f)*(bLeaf ? .47f : 1.f);
        const float Lateral=Sign*SprayRandom.FRandRange(28.f,62.f)*(bLeaf ? .56f : 1.f);
        FHFSplash& Bead = Splashes[NextSplash];
        NextSplash = (NextSplash+1)%Splashes.Num();
        Bead.Origin = Path.Contact + Path.Normal*.32;
        Bead.Velocity = Path.Normal*Bounce + Side*Lateral + Runoff;
        Bead.Age = AgeAtStart;
        Bead.Width = SprayRandom.FRandRange(.47f,.87f)*(bLeaf ? .7f : 1.f);
        // End at the local contact plane or let the mist dissipate first
        // for steeply tilted surfaces. All lengths and velocities use cm.
        const float Deceleration = -Gravity*static_cast<float>(Path.Normal.Z);
        Bead.Lifetime = Deceleration>1.f ? FMath::Min(.225f,2.f*Bounce/Deceleration) : .13f;
    }
}

void AHFWeather::UpdateDrips(float DeltaSeconds,float Gravity)
{
    const float Acceleration=FMath::Max(1.f,-Gravity);
    for (int32 I=0; I<Drips.Num(); ++I)
    {
        auto& Drip=Drips[I];
        auto& Path=Drip.Path;
        auto& Pose=Poses[Paths.Num()+I];
        const float Size=Drip.Radius;
        const float StartTime=Drip.Delay;
        Drip.Delay=FMath::Max(0.f,StartTime-DeltaSeconds);
        if (Drip.Delay>0.f)
        {
            // A pendant bead grows at the lip before its weight releases it.
            const float Width=Size*(1.f-FMath::SmoothStep(0.f,.32f,Drip.Delay));
            Pose=Width>.05f ? FTransform(FQuat::Identity,Path.Start-FVector(0,0,Width*.72f),
                FVector(Width,Width,Width*1.45f)*.01) : HiddenBead;
            continue;
        }
        const float Dt=DeltaSeconds-StartTime;
        Path.Distance+=Path.Speed*Dt+.5f*Acceleration*Dt*Dt;
        Path.Speed+=Acceleration*Dt;
        if (Path.Distance>=Path.Travel)
        {
            const float HitSpeed=FMath::Sqrt(2.f*Acceleration*Path.Travel);
            const float Overshoot=(Path.Speed-HitSpeed)/Acceleration;
            Path.Speed=HitSpeed;
            Spray(Path,Overshoot-DeltaSeconds,Gravity);
            Path.Distance=Path.Speed=0.f;
            Drip.Delay=Drip.bEave ? SprayRandom.FRandRange(.07f,.49f) : SprayRandom.FRandRange(.3f,1.43f);
            Pose=HiddenBead;
            continue;
        }
        const float Length=1.45f*Size+Path.Speed*.009f;
        const float Center=FMath::Max(.5f*Length,Path.Distance-.5f*Length);
        Pose=FTransform(FQuat::Identity,Path.Start-FVector(0,0,Center),FVector(Size,Size,Length)*.01);
    }
}

void AHFWeather::UpdateSplashes(float DeltaSeconds, float Gravity)
{
    for (int32 Index=0; Index<Splashes.Num(); ++Index)
    {
        FHFSplash& Bead = Splashes[Index];
        if (Bead.Lifetime<=0.f) continue;
        FTransform& Pose = Poses[Paths.Num()+Drips.Num()+Index];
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
        if (const APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(),0); Player && Area==0)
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

void AHFWeather::UpdateLocalRain(float DeltaSeconds)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    LocalTimer-=DeltaSeconds;
    if (LocalTimer>0.f && Strength>0.f) return;
    LocalTimer=.085f;
    double RoofDistance=1400.*1400., LeafDistance=840.*840.;
    const APawn* Player=UGameplayStatics::GetPlayerPawn(GetWorld(),0);
    if (Player && Strength>0.f)
    {
        const FVector Ear=Player->GetPawnViewLocation();
        for (const auto& Path : Paths)
        {
            if (Path.Surface==EHFSurface::Roof && Path.Contact.Z>180.)
                RoofDistance=FMath::Min(RoofDistance,FVector::DistSquared(Ear,Path.Contact));
            if (Path.Surface==EHFSurface::Leaf)
                LeafDistance=FMath::Min(LeafDistance,FVector::DistSquared(Ear,Path.Contact));
        }
    }
    const float RoofGain=1.f-FMath::SmoothStep(180.f,1400.f,static_cast<float>(FMath::Sqrt(RoofDistance)));
    const float LeafGain=1.f-FMath::SmoothStep(95.f,840.f,static_cast<float>(FMath::Sqrt(LeafDistance)));
    EaveLoop=HFAudio::UpdateLoop(Eaves,EaveLoop,HFAudio::ECue::RainEaves,.32f*RoofGain*Strength);
    LeafLoop=HFAudio::UpdateLoop(Leaves,LeafLoop,HFAudio::ECue::RainLeaves,.81f*LeafGain*Strength);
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
    if (Strength>0.f || EaveLoop || LeafLoop) UpdateLocalRain(DeltaSeconds);
    if (!bRaining && Strength == 0.f)
    {
        if (Previous>0.f)
        {
            for (int32 Index=0; Index<Splashes.Num(); ++Index)
            {
                Splashes[Index].Lifetime = 0.f;
                Poses[Paths.Num()+Drips.Num()+Index] = HiddenBead;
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
        if (Area==0 && !Path.bChecked && Path.Distance>=Path.Travel-24.f)
        {
            Path.bChecked=true;
            CheckTruck(GetWorld(),Path,Poses[Index].GetScale3D().Z*50.);
        }
        if (Path.Distance>=Path.Travel)
        {
            Path.bChecked=false;
            Path.Distance = FMath::Fmod(Path.Distance,Path.Travel);
            // A drop may have landed partway through this frame. Preserve
            // the elapsed portion so that even slow frames show the right arc.
            const float SinceImpact = Path.Distance/Path.Speed;
            if (SinceImpact<.225f) Spray(Path,SinceImpact-DeltaSeconds,Gravity);
        }
        Poses[Index].SetLocation(Path.Start+FallDirection*Path.Distance);
    }
    UpdateDrips(DeltaSeconds,Gravity);
    UpdateSplashes(DeltaSeconds,Gravity);
    if (!Poses.IsEmpty()) Rain->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}
