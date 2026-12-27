#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HFImpacts.generated.h"

class UDecalComponent;
class UMaterialInterface;
class UInstancedStaticMeshComponent;
class UPrimitiveComponent;
class USoundAttenuation;
class UStaticMesh;

// Resolve the original material even after the weather has applied dynamic instances.
enum class EHFSurface : uint8
{
    Stone, Metal, Glass, Wood, Leaf, Earth, Rubber, Cloth, Water, Roof, Street
};

struct FHFFragment
{
    FVector Origin = FVector::ZeroVector;
    FVector Direction = FVector::UpVector;
    TWeakObjectPtr<UPrimitiveComponent> Anchor;
    float Age = 0;
    float Lifetime = 0;
    float Size = 1;
    float Twist = 0;
};

struct FHFFragmentPool
{
    TArray<FHFFragment> Slots;
    TArray<FTransform> Transforms;
    int32 Next = 0;
    bool bActive = false;
};

// One actor for the entire local session. Fixed rings bound the number of
// fragments and marks even in the workshop, where the targets never disappear.
UCLASS()
class HELLISHFRONTIER_API AHFImpacts : public AActor
{
    GENERATED_BODY()

public:
    AHFImpacts();
    virtual void Tick(float DeltaSeconds) override;
    static EHFSurface SurfaceAt(const FHitResult& Hit);
    void Strike(const FHitResult& Hit, bool bTarget, bool bRaining);
    void Clear();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Plane;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;
    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> Attenuation;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> Crater;
    TArray<TWeakObjectPtr<UDecalComponent>> Scars;
    bool MarkWall(const FHitResult& Hit);

    TArray<FHFFragmentPool> Pools;
    FRandomStream Variation{4719};
    FHFFragment& Allocate(int32 Brush,float Lifetime,float Size);
};
