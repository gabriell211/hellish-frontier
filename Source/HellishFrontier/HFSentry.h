#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HFSentry.generated.h"

class AHFImpacts;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundAttenuation;
class UAudioComponent;
struct FHFMark;
struct FHFEnemyShot;

// A single movable target actor owns its gun, magazine, light and tracer. The
// shared simulation owns all aim, cadence, magazine counts and health changes.
UCLASS()
class HELLISHFRONTIER_API AHFSentry : public AActor
{
    GENERATED_BODY()

public:
    AHFSentry();
    void Present(const FHFMark& Mark,const FVector& Eye,bool bPreview);
    void Hide();
    bool Fire(const FHFEnemyShot& Shot,AHFImpacts* Impacts,bool bWet);
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Chassis;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Gun;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Magazine;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UStaticMeshComponent> Tracer;
    UPROPERTY(VisibleAnywhere, Category="Frontier")
    TObjectPtr<UPointLightComponent> Light;
    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> Attenuation;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> Weapons;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> Magazines;
    TWeakObjectPtr<UAudioComponent> ReloadVoice;
    float TrailLeft=0.f;
    int32 Equipped=INDEX_NONE;
    bool bCycling=false;
};
