#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGLightOrb.generated.h"

class USphereComponent;
class USceneComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

UCLASS()
class LITTLEGLOW_API ALGLightOrb : public AActor
{
    GENERATED_BODY()

public:
    ALGLightOrb();

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Light Orb")
    void ResetOrb();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> PickupCollision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> OrbMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<class USoundBase> PickupSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Orb",
        meta = (ClampMin = "0.0"))
    float EnergyAmount = 25.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Orb|Absorption",
        meta = (ClampMin = "0.01"))
    float ParticleScale = 0.20f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Orb|Absorption")
    FName AbsorptionTargetComponentName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Orb|Absorption")
    FVector AbsorptionTargetOffset = FVector::ZeroVector;

private:
    bool IsTouchingSpacePawn(const class ASpaceLightPawn* SpacePawn) const;
    void TryConsume(class ASpaceLightPawn* SpacePawn);

    UFUNCTION()
    void HandleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    void TickAbsorption(float DeltaTime);

    struct FAbsorptionMote
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        FVector ScatterOffset = FVector::ZeroVector;
        float Delay = 0.0f;
        float Size = 1.0f;
    };

    TArray<FAbsorptionMote> AbsorptionMotes;
    TWeakObjectPtr<class ASpaceLightPawn> AbsorptionTarget;
    FVector AbsorptionOrigin = FVector::ZeroVector;
    FVector InitialOrbScale = FVector::OneVector;
    float AbsorptionElapsed = 0.0f;
    float AppliedEnergyAmount = 0.0f;

    bool bConsumed = false;
};
