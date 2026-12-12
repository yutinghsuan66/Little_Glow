#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGChasingAnimatedObstacle.generated.h"

class USceneComponent;
class UBoxComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UPrimitiveComponent;
class ASpaceLightPawn;

UCLASS()
class LITTLEGLOW_API ALGChasingAnimatedObstacle : public AActor
{
    GENERATED_BODY()

public:
    ALGChasingAnimatedObstacle();

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Obstacle")
    void ActivateObstacle();

    UFUNCTION(BlueprintCallable, Category = "Obstacle")
    void ResetObstacle();

protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> HitBox;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    TObjectPtr<UAnimSequence> Animation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
    FVector HitBoxExtent = FVector(80.0f, 80.0f, 60.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chase",
        meta = (ClampMin = "0.0", Units = "cm/s"))
    float ChaseSpeed = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chase")
    bool bFollowPlayerX = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chase")
    bool bFollowPlayerZ = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chase",
        meta = (ClampMin = "0.0", Units = "s"))
    float StartDelay = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
    bool bHiddenUntilActivated = true;

private:
    UFUNCTION()
    void HandleHitBoxBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    void BeginChase();

    FVector StartLocation = FVector::ZeroVector;
    TObjectPtr<ASpaceLightPawn> TargetPlayer = nullptr;

    FTimerHandle StartDelayTimer;

    bool bActivated = false;
    bool bChasing = false;
};
