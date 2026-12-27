#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HFPickup.generated.h"

class UAudioComponent;
class USoundAttenuation;
class UStaticMesh;
class UStaticMeshComponent;
enum class EHFSurface : uint8;

// Each window and each tyre has its own render and query geometry. The
// character keeps its existing pathing footprint around the parked truck.
UCLASS()
class HELLISHFRONTIER_API AHFPickup : public AActor
{
    GENERATED_BODY()

public:
    AHFPickup();
    virtual void Tick(float DeltaSeconds) override;
    void Restore();
    bool DamagePart(const FHitResult& Hit,EHFSurface& Surface,USoundAttenuation* Attenuation);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Panels;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> Profiles;
    TArray<TWeakObjectPtr<UAudioComponent>> Sounds;
    float Elapsed[4]{};
    void Pose();
};
