#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HFTraining.h"
#include "HFAudio.h"
#include "HFCharacter.generated.h"

class UAudioComponent;
class UCameraComponent;
class UHFCareer;
class UInputComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USoundAttenuation;
class UStaticMeshComponent;

UCLASS()
class HELLISHFRONTIER_API AHFCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHFCharacter();
    virtual void Tick(float DeltaSeconds) override;
    const FHFTraining& GetSession() const { return Session; }
    const UHFCareer* GetCareer() const { return Career.Get(); }
    float GetAimAlpha() const { return AimAlpha; }
    FString Caption() const { return CaptionTime>0.f ? Feedback : FString(); }
    bool IsRecord() const { return bImproved; }
    bool CanSave() const { return bSaved; }
    bool ShowingHelp() const { return bHelp; }
    bool ShowingMap() const { return bMap; }
    bool ShowingGear() const { return bGear; }
    void Pick(int32 Slot);
    int32 DisplayWeapon() const;
    void Visit(int32 Sector);

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Carbine;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Magazine;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Support;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Grip;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Suppressor;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Blade;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> MedicalGrip;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> GrenadeHand;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> ThrowHand;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Projectile;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UPointLightComponent> BurstLight;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> BurstLayers;
    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> GrenadeAudio;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> GearBackdrop;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TArray<TObjectPtr<UStaticMeshComponent>> Gear;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY(Transient)
    TObjectPtr<UHFCareer> Career;
    TWeakObjectPtr<UAudioComponent> Instructor;
    TWeakObjectPtr<UAudioComponent> SlideSound;
    TWeakObjectPtr<UAudioComponent> HandlingSound;

    FHFTraining Session;
    float AimAlpha = 0.f;
    float CurrentZoom = 2.f;
    float StepProgress = .5f;
    bool bRightFoot = false;
    bool bStepping = false;
    bool bSliding = false;
    float FlashLeft = 0.f;
    float ForwardAxis = 0.f;
    float StrafeAxis = 0.f;
    float CaptionTime = 0.f;
    FString Feedback;
    bool bTrigger = false;
    bool bWantsAim = false;
    bool bWantsSprint = false;
    bool bImproved = false;
    bool bSaved = true;
    bool bFinalized = false;
    bool bHelp = false;
    bool bMap = false;
    bool bGear = false;
    bool Busy() const { return Session.Heal>0.f || Session.Slash>0.f || Session.Toss>0.f; }
    float BurstAge = -1.f;
    TArray<FTransform> BurstTransforms;
    void SetupGrenade();
    void StartThrow();
    void ResetGrenade();
    void UpdateGrenade(float DeltaSeconds, bool bDetonated);
    void DrawBurst(const FVector& Center);
    void StartKnife();
    void StartHeal();
    void StrikeKnife();
    void ToggleGear();
    void ToggleVest() { Pick(3); }
    void ToggleKnife() { Pick(4); }
    void ToggleMedkit() { Pick(5); }
    void ToggleGrenade() { Pick(6); }
    void PresentGear();
    void AnimateGear(FVector& Offset);

    void BeginStage(int32 Stage, bool bTour=false);
    void AnnounceStage();
    void FinishStage();
    void ToggleMap();
    void OpenPanel(bool bEquipment);
    void CloseMap();
    void SaveProgress();
    void PlayVoice(HFAudio::ECue Cue);
    void SyncLoadout();
    void SyncPosition();
    void UpdateFootsteps(float Distance, bool bLanded);
    HFAudio::ECue FootstepCue() const;
    void EndSlideSound();
    void Forward(float Value) { ForwardAxis=Value; }
    void Strafe(float Value) { StrafeAxis=Value; }
    void Turn(float Value);
    void Look(float Value);
    void StartJump() { if (!bHelp) Session.Jump(); }
    void StartSprint() { bWantsSprint=!bHelp; }
    void EndSprint() { bWantsSprint=false; }
    void StartAim() { bWantsAim=!bHelp && !Busy() && Session.Stage!=3; }
    void EndAim() { bWantsAim=false; }
    void ZoomIn() { ChangeZoom(1); }
    void ZoomOut() { ChangeZoom(-1); }
    void ChangeZoom(int32 Delta);
    void StartFire();
    void EndFire() { bTrigger=false; }
    void FireShot();
    void BeginReload();
    void StopHandlingSound();
    void AnimateMagazine(float Progress, const FRotator& BodyRotation);
    void AnimateSuppressor(float Progress);
    void AnimateWeapon(float DeltaSeconds);
    void ToggleRain();
    void NextLight();
    void NextWeapon();
    void SelectWeapon(int32 Index);
    void NextOptic();
    void ToggleSuppressor();
    void UseDoor();
    void Slide() { if (!bHelp) Session.Duck(); }
    void ShowHelp();
    void NextStage();
    void RestartRun();
    void ToggleExplore() { BeginStage(0,!Session.Exploring); }
    void Village() { BeginStage(0); }
    void Range() { BeginStage(1); }
    void Urban() { BeginStage(2); }
    void Course() { BeginStage(3); }
    void Precision() { BeginStage(4); }
    void Robots() { BeginStage(5); }
    void Workshop() { BeginStage(6); }
    void Plaza() { BeginStage(7); }
};
