#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HFDrill.h"
#include "HFCharacter.generated.h"

class UCameraComponent;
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

    const FHFDrill& GetDrill() const { return Drill; }
    float GetAimAlpha() const { return AimAlpha; }
    bool IsExploring() const { return bExploring; }
    float GetRecoil() const { return Recoil; }

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Carbine;

    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UPointLightComponent> Flash;

    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> Plates;

    FHFDrill Drill;
    FTransform SpawnPose;
    float ScanDelay = 0.f;
    float AimAlpha = 0.f;
    float Recoil = 0.f;
    float StepPhase = 0.f;
    float FlashLeft = 0.f;
    void ToggleExplore();
    void ToggleRain();
    bool bExploring = false;
    bool bTrigger = false;
    bool bWantsAim = false;
    bool bWantsSprint = false;

    void FindPlates();
    void RestartRun();
    void CompleteRun();
    void Forward(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void Look(float Value);
    void StartJump();
    void EndJump();
    void StartSprint();
    void EndSprint();
    void StartAim();
    void EndAim();
    void StartFire();
    void EndFire();
    void FireShot();
    void ConfirmHit(AActor* Plate);
    void BeginReload();
    void AnimateWeapon(float DeltaSeconds);
};
