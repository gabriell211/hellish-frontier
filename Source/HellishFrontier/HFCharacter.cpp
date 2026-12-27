#include "HFCharacter.h"
#include "HFCareer.h"
#include "HFGameMode.h"
#include "Components/AudioComponent.h"
#include "HFWeather.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    const FVector HipPosition(2, 14, -6.9);
    const FRotator HipRotation(0, -6, 0);
    const FString CareerSlot(TEXT("SerraDoSino_Training"));
    const TCHAR* GunModel[] = {TEXT("Carbine"),TEXT("SMG"),TEXT("Marksman")};
    const TCHAR* GunLabel[] = {TEXT("Carabina"),TEXT("Submetralhadora"),TEXT("Fuzil de precisão")};
    constexpr float Muzzles[] = {70.f,57.f,91.f};
    constexpr HFAudio::ECue Reports[] = {
        HFAudio::ECue::Shot07,HFAudio::ECue::Shot09,HFAudio::ECue::Shot12
    };

    UStaticMesh* LoadGun(const TCHAR* Name)
    {
        const FString Asset = FString::Printf(TEXT("/Game/Serra/V03/SM_%s.SM_%s"),Name,Name);
        return LoadObject<UStaticMesh>(nullptr,*Asset);
    }
}

AHFCharacter::AHFCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 76));
    Camera->bUsePawnControlRotation = true;
    Camera->SetFieldOfView(88.f);

    Carbine = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Carbine"));
    Carbine->SetupAttachment(Camera);
    Carbine->SetRelativeLocationAndRotation(HipPosition, HipRotation);
    Carbine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Carbine->SetGenerateOverlapEvents(false);
    Carbine->SetOnlyOwnerSee(true);
    Carbine->SetCastShadow(false);

    Suppressor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Suppressor"));
    Suppressor->SetupAttachment(Carbine);
    Suppressor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Suppressor->SetGenerateOverlapEvents(false);
    Suppressor->SetOnlyOwnerSee(true);
    Suppressor->SetCastShadow(false);

    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    Flash->SetupAttachment(Carbine);
    Flash->SetRelativeLocation(FVector(71, 0, -9.7));
    Flash->SetAttenuationRadius(250.f);
    Flash->SetLightColor(FLinearColor(1.f, 0.45f, 0.1f));
    Flash->SetCastShadow(false);
    Flash->SetIntensity(3600.f);
    Flash->SetVisibility(false);
}

void AHFCharacter::BeginPlay()
{
    Super::BeginPlay();
    HFAudio::Preload();
    // HFTraining is the sole source of motion and contact rules in both builds.
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->SetComponentTickEnabled(false);
    SetActorEnableCollision(false);
    Suppressor->SetStaticMesh(LoadGun(TEXT("Silencer")));
    if (UGameplayStatics::DoesSaveGameExist(CareerSlot,0))
        Career = Cast<UHFCareer>(UGameplayStatics::LoadGameFromSlot(CareerSlot,0));
    if (!Career) Career = NewObject<UHFCareer>(this);
    Career->Initialize();
    Session.Equip(Career->Gun,Career->Optic,Career->bSuppressor);
    BeginStage(0);
}

void AHFCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("HFForward", this, &AHFCharacter::Forward);
    Input->BindAxis("HFStrafe", this, &AHFCharacter::Strafe);
    Input->BindAxis("HFTurn", this, &AHFCharacter::Turn);
    Input->BindAxis("HFLook", this, &AHFCharacter::Look);
    Input->BindAction("HFJump", IE_Pressed, this, &AHFCharacter::StartJump);
    Input->BindAction("HFSprint", IE_Pressed, this, &AHFCharacter::StartSprint);
    Input->BindAction("HFSprint", IE_Released, this, &AHFCharacter::EndSprint);
    Input->BindAction("HFAim", IE_Pressed, this, &AHFCharacter::StartAim);
    Input->BindAction("HFAim", IE_Released, this, &AHFCharacter::EndAim);
    Input->BindAction("HFFire", IE_Pressed, this, &AHFCharacter::StartFire);
    Input->BindAction("HFFire", IE_Released, this, &AHFCharacter::EndFire);
    Input->BindAction("HFReload", IE_Pressed, this, &AHFCharacter::BeginReload);
    Input->BindAction("HFExplore", IE_Pressed, this, &AHFCharacter::ToggleExplore);
    Input->BindAction("HFRain", IE_Pressed, this, &AHFCharacter::ToggleRain);
    Input->BindAction("HFRetry", IE_Pressed, this, &AHFCharacter::RestartRun);
    Input->BindAction("HFVillage", IE_Pressed, this, &AHFCharacter::Village);
    Input->BindAction("HFRange", IE_Pressed, this, &AHFCharacter::Range);
    Input->BindAction("HFUrban", IE_Pressed, this, &AHFCharacter::Urban);
    Input->BindAction("HFCourse", IE_Pressed, this, &AHFCharacter::Course);
    Input->BindAction("HFPrecision", IE_Pressed, this, &AHFCharacter::Precision);
    Input->BindAction("HFRobots", IE_Pressed, this, &AHFCharacter::Robots);
    Input->BindAction("HFWorkshop", IE_Pressed, this, &AHFCharacter::Workshop);
    Input->BindAction("HFNext", IE_Pressed, this, &AHFCharacter::NextStage);
    Input->BindAction("HFWeather", IE_Pressed, this, &AHFCharacter::NextLight);
    Input->BindAction("HFHelp", IE_Pressed, this, &AHFCharacter::ShowHelp);
    Input->BindAction("HFSlide", IE_Pressed, this, &AHFCharacter::Slide);
    Input->BindAction("HFUse", IE_Pressed, this, &AHFCharacter::UseDoor);
    Input->BindAction("HFWeapon", IE_Pressed, this, &AHFCharacter::NextWeapon);
    Input->BindAction("HFOptic", IE_Pressed, this, &AHFCharacter::NextOptic);
    Input->BindAction("HFSuppressor", IE_Pressed, this, &AHFCharacter::ToggleSuppressor);
}

void AHFCharacter::PlayVoice(HFAudio::ECue Cue)
{
    if (Instructor.IsValid()) Instructor->Stop();
    Instructor=HFAudio::Play(this,Cue,.86f);
}

void AHFCharacter::SaveProgress()
{
    Career->Gun=Session.Weapon;
    Career->Optic=Session.Optic;
    Career->bSuppressor=Session.Suppressed;
    bSaved=UGameplayStatics::SaveGameToSlot(Career,CareerSlot,0);
}

void AHFCharacter::BeginStage(int32 Stage, bool bTour)
{
    Session.Begin(Stage);
    Session.Exploring=bTour;
    bTrigger=bWantsAim=bWantsSprint=bImproved=bFinalized=bHelp=false;
    EndSlideSound();
    AimAlpha=FlashLeft=CaptionTime=0.f;
    StepProgress=.5f;
    bRightFoot=bStepping=false;
    if (GetController()) GetController()->SetControlRotation(FRotator::ZeroRotator);
    SetActorRotation(FRotator::ZeroRotator);
    SyncLoadout();
    SyncPosition();
    AnimateWeapon(0.f);
    if (bTour)
    {
        if (Instructor.IsValid()) Instructor->Stop();
    }
    else
        PlayVoice(static_cast<HFAudio::ECue>(static_cast<int32>(HFAudio::ECue::Brief0)+Session.Stage));
}

void AHFCharacter::ShowHelp()
{
    bHelp=!bHelp;
    if (!bHelp) return;
    bTrigger=bWantsAim=bWantsSprint=false;
    EndSlideSound();
    FlashLeft=0.f;
    Flash->SetVisibility(false);
}

void AHFCharacter::FinishStage()
{
    if (!Session.Status || bFinalized) return;
    bFinalized=true;
    bTrigger=bWantsSprint=bWantsAim=bHelp=false;
    EndSlideSound();
    if (Session.Status==2)
    {
        PlayVoice(HFAudio::ECue::Retry);
        return;
    }
    if (!Career || !Career->Records.IsValidIndex(Session.Stage)) return;
    const bool bAlreadyWon=Career->Graduated();
    const int32 I=Session.Stage;
    bImproved=Session.Score()>Career->Records[I];
    Career->Records[I]=FMath::Max(Career->Records[I],Session.Score());
    Career->Medals[I]=FMath::Max(Career->Medals[I],Session.Medal());
    if (Career->BestTimes[I]==0.f || Session.Seconds<Career->BestTimes[I])
        Career->BestTimes[I]=Session.Seconds;
    SaveProgress();
    PlayVoice(!bAlreadyWon && Career->Graduated() ? HFAudio::ECue::Final : HFAudio::ECue::Clear);
}

void AHFCharacter::NextStage()
{
    if (Session.Status==1) BeginStage(Session.Stage+1);
}

void AHFCharacter::NextLight()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>())
        if (auto* Weather=Mode->GetWeather())
        {
            Weather->NextSky();
            Feedback=Weather->Describe();
            CaptionTime=2.f;
        }
}

void AHFCharacter::ToggleRain()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>())
        if (auto* Weather=Mode->GetWeather())
        {
            Weather->ToggleRain();
            Feedback=Weather->Describe();
            CaptionTime=2.f;
        }
}

void AHFCharacter::NextWeapon()
{
    if (Session.Status) return;
    Session.Equip((Session.Weapon+1)%3,Session.Optic,Session.Suppressed);
    Feedback=GunLabel[Session.Weapon];
    CaptionTime=1.6f;
    SyncLoadout();
    SaveProgress();
}

void AHFCharacter::NextOptic()
{
    if (Session.Status) return;
    Session.Equip(Session.Weapon,1-Session.Optic,Session.Suppressed);
    Feedback=Session.Optic ? TEXT("Mira avançada") : TEXT("Mira padrão");
    CaptionTime=1.6f;
    SaveProgress();
}

void AHFCharacter::ToggleSuppressor()
{
    if (Session.Status) return;
    Session.Equip(Session.Weapon,Session.Optic,!Session.Suppressed);
    Feedback=Session.Suppressed ? TEXT("Silenciador instalado") : TEXT("Silenciador removido");
    CaptionTime=1.6f;
    SyncLoadout();
    SaveProgress();
}

void AHFCharacter::SyncLoadout()
{
    const bool bArmed=!Session.Exploring && Session.Stage!=3;
    Carbine->SetStaticMesh(LoadGun(GunModel[Session.Weapon]));
    Carbine->SetVisibility(bArmed);
    const float Muzzle=Muzzles[Session.Weapon];
    Suppressor->SetRelativeLocation(FVector(Muzzle,0,-9.7));
    Suppressor->SetVisibility(bArmed && Session.Suppressed);
    Flash->SetRelativeLocation(FVector(Muzzle+(Session.Suppressed ? 17.f : 1.f),0,-9.7));
    Flash->SetIntensity(Session.Suppressed ? 340.f : 3600.f);
    Flash->SetVisibility(false);
    FlashLeft=0.f;
    bTrigger=false;
}

void AHFCharacter::SyncPosition()
{
    SetActorLocation(FVector(Session.Y,Session.X,Session.Z+.88f)*100.,false,nullptr,
                     ETeleportType::TeleportPhysics);
    BaseEyeHeight=100.f*Session.Eye-88.f;
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>()) Mode->Sync(Session);
}

void AHFCharacter::Turn(float Value)
{
    if (!bHelp && !Session.Status) AddControllerYawInput(Value/FMath::Lerp(1.f,Session.Zoom(),AimAlpha));
}

void AHFCharacter::Look(float Value)
{
    if (!bHelp && !Session.Status) AddControllerPitchInput(Value/FMath::Lerp(1.f,Session.Zoom(),AimAlpha));
}

void AHFCharacter::StartFire()
{
    if (bHelp || Session.Exploring || Session.Stage==3 || Session.Status) return;
    bTrigger=true;
    FireShot();
}

void AHFCharacter::BeginReload()
{
    if (bHelp || Session.ReloadLeft>0.f) return;
    Session.Reload();
    if (Session.ReloadLeft>0.f)
    {
        bTrigger=false;
        HFAudio::Play(this,HFAudio::ECue::Reload,.44f);
    }
}

void AHFCharacter::FireShot()
{
    AHFGameMode* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>();
    if (!Mode || !Session.Fire()) return;
    const float Pitch=(Session.Suppressed ? .84f : 1.f)*FMath::FRandRange(.978f,1.022f);
    constexpr float Gains[]={.53f,.44f,.62f};
    const float Gain=Gains[Session.Weapon]*(Session.Suppressed ? .25f : 1.f);
    HFAudio::Play(this,Reports[Session.Weapon],Gain,Pitch);
    FlashLeft=.052f;
    Flash->SetVisibility(true);

    const FVector Origin=Camera->GetComponentLocation();
    const FRotator Aim=GetControlRotation();
    const FVector Direction=Aim.Vector();
    const FVector Side=FRotator(0,Aim.Yaw,0).RotateVector(FVector::RightVector);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(HFShot),true,this);
    FVector Previous=Origin;
    // Follow the curved trajectory in precision mode, stopping at first contact.
    const int32 Span=Session.Stage==4 ? 3 : 150;
    for (int32 D=Span; D<=150; D+=Span)
    {
        const FVector Point=Origin+100.*(Direction*D+Side*Session.Drift(D)-FVector::UpVector*Session.Drop(D));
        FHitResult Trace;
        if (GetWorld()->LineTraceSingleByChannel(Trace,Previous,Point,ECC_Visibility,Query))
        {
            const int32 Index=Mode->TargetIndex(Trace.GetActor());
            if (Index!=INDEX_NONE && Session.Target(Index).Alive)
            {
                Session.Hit(Index);
                Mode->Sync(Session);
                HFAudio::Play(this,HFAudio::ECue::Hit);
                FinishStage();
            }
            break;
        }
        Previous=Point;
    }
}

HFAudio::ECue AHFCharacter::FootstepCue() const
{
    using HFAudio::ECue;
    if (Session.Stage==2 && Session.Y>6.f)
        return bRightFoot ? ECue::StepWood2 : ECue::StepWood1;

    // The two ranges share a roof and a sandy lip along the firing line.
    const bool bGallery=Session.Stage==1 || Session.Stage==4;
    if (bGallery && Session.Y>1.f)
        return bRightFoot ? ECue::StepDirt2 : ECue::StepDirt1;
    if (!bGallery && Session.Stage!=6)
    {
        const auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>();
        const auto* Weather=Mode ? Mode->GetWeather() : nullptr;
        if (Weather && Weather->IsRaining())
            return bRightFoot ? ECue::StepWet2 : ECue::StepWet1;
    }
    return bRightFoot ? ECue::StepStone2 : ECue::StepStone1;
}

void AHFCharacter::EndSlideSound()
{
    if (SlideSound.IsValid()) SlideSound->FadeOut(.055f,0.f);
    SlideSound.Reset();
    bSliding=false;
}

void AHFCharacter::UpdateFootsteps(float Distance, bool bLanded)
{
    // Only accepted displacement counts. Pushing into a wall, jumping and
    // climbing cannot advance the gait. Landing also works on a standing jump.
    const bool bGrounded=Session.Z<=0.f && !Session.Status;
    const bool bTravel=bGrounded && Distance>.00001f;
    bStepping=bTravel && Session.Slide<=0.f;
    if (bTravel && Session.Slide>0.f)
    {
        if (!bSliding)
        {
            bSliding=true;
            SlideSound=HFAudio::Play(this,HFAudio::ECue::Slide,.48f,FMath::FRandRange(.96f,1.04f));
        }
        StepProgress=0.f;
        return;
    }
    if (bSliding) EndSlideSound();
    if (!bGrounded || (!bStepping && !bLanded)) return;

    const bool bSprinting=bWantsSprint && !bWantsAim;
    if (bLanded) StepProgress=0.f;
    else
    {
        const float Stride=bSprinting ? 1.44f : bWantsAim ? .93f : 1.22f;
        StepProgress+=Distance/Stride;
        if (StepProgress<1.f) return;
        // Keep the remainder but avoid a burst of simultaneous steps after a hitch.
        StepProgress=FMath::Fmod(StepProgress,1.f);
    }
    const float Gain=bLanded ? .66f : bSprinting ? .46f : bWantsAim ? .23f : .33f;
    const float Pitch=bLanded ? .89f : bSprinting ? 1.06f : .98f;
    HFAudio::Play(this,FootstepCue(),Gain*FMath::FRandRange(.92f,1.08f),
                  Pitch*FMath::FRandRange(.955f,1.045f));
    bRightFoot=!bRightFoot;
}

void AHFCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Career || bHelp) return;
    const float Yaw=FMath::DegreesToRadians(static_cast<float>(GetControlRotation().Yaw));
    const float Walk=bWantsAim ? .54f : 1.f;
    const int32 Threat=Session.Threat();
    const float OldX=Session.X, OldY=Session.Y, OldZ=Session.Z;
    Session.Move(DeltaSeconds,StrafeAxis*Walk,ForwardAxis*Walk,Yaw,bWantsSprint && !bWantsAim);
    SyncPosition();
    const float Distance=FMath::Sqrt(FMath::Square(Session.X-OldX)+FMath::Square(Session.Y-OldY));
    UpdateFootsteps(Distance,OldZ>0.f && Session.Z<=0.f);
    // A robot relinquishes its lock on firing, even when the player dodges.
    if (Threat>=0 && Session.Threat()!=Threat)
        HFAudio::Play(this,HFAudio::ECue::Shot,.23f,.74f);
    FinishStage();
    FlashLeft-=DeltaSeconds;
    CaptionTime-=DeltaSeconds;
    if (bTrigger) FireShot();
    AnimateWeapon(DeltaSeconds);
}

void AHFCharacter::AnimateWeapon(float DeltaSeconds)
{
    const bool bScoped=bWantsAim && !Session.Status && !Session.ReloadLeft && Session.Stage!=3;
    AimAlpha=FMath::FInterpTo(AimAlpha,bScoped ? 1.f : 0.f,DeltaSeconds,17.f);
    const float Hip=1.f-AimAlpha;
    const float Bob=bStepping ? (bWantsSprint ? 1.f : .67f)*Hip : 0.f;
    const float StepPhase=UE_PI*(StepProgress+(bRightFoot ? 1.f : 0.f));
    const float Lower=FMath::Sin(UE_PI*Session.ReloadLeft/1.45f);
    FVector Offset=HipPosition*Hip;
    Offset.X-=Session.Recoil*2.2f;
    Offset.Y+=Bob*FMath::Sin(StepPhase)*.85f-Lower*4.5f;
    Offset.Z+=Bob*FMath::Cos(StepPhase*2.f)*.45f-Lower*9.f;
    const FRotator Rotation(Session.Recoil*(.65f+Hip*1.4f)-Lower*14.f,
        HipRotation.Yaw*Hip,Lower*-32.f+Session.Slide*21.f);
    Carbine->SetRelativeLocationAndRotation(Offset,Rotation);
    const float Magnification=FMath::Lerp(1.f,Session.Zoom(),AimAlpha);
    Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f*FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(44.f))/Magnification))+Session.Recoil*.65f);
    Flash->SetVisibility(FlashLeft>0.f);
}
