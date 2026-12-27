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
class UPointLightComponent;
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

    void BeginStage(int32 Stage, bool bTour=false);
    void AnnounceStage();
    void FinishStage();
    void ToggleMap();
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
    void StartAim() { bWantsAim=!bHelp && Session.Stage!=3; }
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
