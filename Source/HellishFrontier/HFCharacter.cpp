#include "HFCharacter.h"
#include "HFAudio.h"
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
    const FName PlateTag(TEXT("HFPlate"));
}

AHFCharacter::AHFCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 395.f;
    GetCharacterMovement()->JumpZVelocity = 375.f;
    GetCharacterMovement()->AirControl = 0.32f;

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
    SpawnPose = GetActorTransform();
    // The editor import step creates the mesh after the first module build.
    Carbine->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Serra/V02/SM_Carbine.SM_Carbine")));
}

void AHFCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("HFForward", this, &AHFCharacter::Forward);
    Input->BindAxis("HFStrafe", this, &AHFCharacter::Strafe);
    Input->BindAxis("HFTurn", this, &AHFCharacter::Turn);
    Input->BindAxis("HFLook", this, &AHFCharacter::Look);
    Input->BindAction("HFJump", IE_Pressed, this, &AHFCharacter::StartJump);
    Input->BindAction("HFJump", IE_Released, this, &AHFCharacter::EndJump);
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
}

void AHFCharacter::FindPlates()
{
    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), PlateTag, Found);
    for (AActor* Plate : Found) Plates.Add(Plate);
    Drill.Reset(Plates.Num());
    ScanDelay = 1.f;
}

void AHFCharacter::ToggleRain()
{
    AActor* Weather = UGameplayStatics::GetActorOfClass(GetWorld(),AHFWeather::StaticClass());
    if (AHFWeather* Sky = Cast<AHFWeather>(Weather)) Sky->ToggleRain();
}

void AHFCharacter::ToggleExplore()
{
    bExploring = !bExploring;
    Carbine->SetVisibility(!bExploring);
    FlashLeft = 0.f;
    Flash->SetVisibility(false);
    bTrigger = bWantsAim = false;
    Drill.Reset(Plates.Num());
    TArray<AActor*> Targets;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("HFStands"), Targets);
    for (AActor* Plate : Plates) Targets.Add(Plate);
    for (AActor* Target : Targets)
    {
        if (!IsValid(Target)) continue;
        Target->SetActorHiddenInGame(bExploring);
        Target->SetActorEnableCollision(!bExploring);
    }
}

void AHFCharacter::RestartRun()
{
    if (bExploring) ToggleExplore();
    for (AActor* Plate : Plates)
    {
        if (!IsValid(Plate)) continue;
        Plate->SetActorHiddenInGame(false);
        Plate->SetActorEnableCollision(true);
    }

    Drill.Reset(Plates.Num());
    StopJumping();
    GetCharacterMovement()->StopMovementImmediately();
    SetActorTransform(SpawnPose, false, nullptr, ETeleportType::TeleportPhysics);
    if (GetController()) GetController()->SetControlRotation(SpawnPose.Rotator());
    bTrigger = bWantsSprint = bWantsAim = false;
    Recoil = StepPhase = AimAlpha = FlashLeft = 0.f;
    AnimateWeapon(0.f);
}

void AHFCharacter::CompleteRun()
{
    GetCharacterMovement()->StopMovementImmediately();
    bTrigger = bWantsSprint = bWantsAim = false;
}

void AHFCharacter::Forward(float Value)
{
    if (Drill.Finished() || FMath::IsNearlyZero(Value)) return;
    if (!bExploring) Drill.Start();
    AddMovementInput(GetActorForwardVector(), Value);
}

void AHFCharacter::Strafe(float Value)
{
    if (Drill.Finished() || FMath::IsNearlyZero(Value)) return;
    if (!bExploring) Drill.Start();
    AddMovementInput(GetActorRightVector(), Value);
}

void AHFCharacter::Turn(float Value)
{
    if (!Drill.Finished()) AddControllerYawInput(Value * (1.f - 0.48f * AimAlpha));
}

void AHFCharacter::Look(float Value)
{
    if (!Drill.Finished()) AddControllerPitchInput(Value * (1.f - 0.48f * AimAlpha));
}

void AHFCharacter::StartJump()
{
    if (Drill.Finished()) return;
    if (!bExploring) Drill.Start();
    Jump();
}

void AHFCharacter::EndJump() { StopJumping(); }
void AHFCharacter::StartSprint() { bWantsSprint = true; }
void AHFCharacter::EndSprint() { bWantsSprint = false; }
void AHFCharacter::StartAim() { bWantsAim = true; }
void AHFCharacter::EndAim() { bWantsAim = false; }
void AHFCharacter::EndFire() { bTrigger = false; }

void AHFCharacter::StartFire()
{
    if (bExploring) return;
    bTrigger = true;
    FireShot();
}

void AHFCharacter::BeginReload()
{
    if (!Drill.Reload()) return;
    HFAudio::Play(this, HFAudio::ECue::Reload);
    bTrigger = false;
}

void AHFCharacter::FireShot()
{
    if (!Drill.TryFire()) return;
    HFAudio::Play(this, HFAudio::ECue::Shot);

    Recoil = 1.f;
    FlashLeft = 0.045f;
    Flash->SetVisibility(true);
    const FVector Start = Camera->GetComponentLocation();
    const FVector End = Start + GetControlRotation().Vector() * 15000.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HFShot), true, this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        AActor* Plate = Hit.GetActor();
        if (Plate && Plate->ActorHasTag(PlateTag) && Plate->GetActorEnableCollision())
        {
            ConfirmHit(Plate);
        }
    }
}

void AHFCharacter::ConfirmHit(AActor* Plate)
{
    Plate->SetActorHiddenInGame(true);
    Plate->SetActorEnableCollision(false);
    Drill.Hit();
    HFAudio::Play(this, HFAudio::ECue::Hit);
    if (Drill.Finished()) CompleteRun();
}

void AHFCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Waiting until Tick includes plates created by the map's BeginPlay.
    if (Plates.IsEmpty())
    {
        ScanDelay -= DeltaSeconds;
        if (ScanDelay <= 0.f) FindPlates();
    }

    Drill.Advance(DeltaSeconds);
    FlashLeft -= DeltaSeconds;
    Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaSeconds, 16.f);
    if (bTrigger) FireShot();
    GetCharacterMovement()->MaxWalkSpeed = bWantsAim ? 215.f :
        (bWantsSprint && !bTrigger && !Drill.Reloading() ? 635.f : 395.f);
    AnimateWeapon(DeltaSeconds);
}

void AHFCharacter::AnimateWeapon(float DeltaSeconds)
{
    const bool bScoped = bWantsAim && !Drill.Reloading() && !Drill.Finished();
    AimAlpha = FMath::FInterpTo(AimAlpha, bScoped ? 1.f : 0.f, DeltaSeconds, 17.f);
    const float Hip = 1.f - AimAlpha;
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    const float Bob = GetCharacterMovement()->IsMovingOnGround() ?
        FMath::Min(1.f, Speed / 550.f) * Hip : 0.f;
    StepPhase += DeltaSeconds * Speed * 0.029f;
    const float Lower = FMath::Sin(UE_PI * Drill.ReloadLeft / FHFDrill::ReloadSeconds);

    // The optic's axis coincides with the camera at AimAlpha == 1.
    FVector Offset = HipPosition * Hip;
    Offset.X -= Recoil * 2.2f;
    Offset.Y += Bob * FMath::Sin(StepPhase) * 0.85f - Lower * 4.5f;
    Offset.Z += Bob * FMath::Cos(StepPhase * 2.f) * 0.45f - Lower * 9.f;
    const FRotator Rotation(Recoil * (0.65f + Hip * 1.4f) - Lower * 14.f,
        HipRotation.Yaw * Hip, Lower * -32.f);
    Carbine->SetRelativeLocationAndRotation(Offset, Rotation);
    Camera->SetFieldOfView(88.f - AimAlpha * 36.f + Recoil * 0.65f);
    Flash->SetVisibility(FlashLeft > 0.f);
}
