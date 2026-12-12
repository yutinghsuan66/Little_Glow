#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGMovingAnimatedObstacle.generated.h"

class USceneComponent;
class UBoxComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UPrimitiveComponent;
class ATriggerBox;

UENUM(BlueprintType)
enum class ELGAnimatedObstacleMovementMode : uint8
{
    Original = 0 UMETA(DisplayName = "Original (Straight Movement)"),
    ChasePlayer = 2 UMETA(DisplayName = "Chase Player")
};

UCLASS()
class LITTLEGLOW_API ALGMovingAnimatedObstacle : public AActor
{
    GENERATED_BODY()

public:
    ALGMovingAnimatedObstacle();

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Obstacle")
    void ActivateObstacle();

    UFUNCTION(BlueprintCallable, Category = "Obstacle")
    void ResetObstacle();

protected:
    virtual void BeginPlay() override;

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

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    ELGAnimatedObstacleMovementMode MovementMode = ELGAnimatedObstacleMovementMode::Original;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::Original", EditConditionHides))
    FVector MoveOffset = FVector(-2000.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.01", Units = "s", EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::Original", EditConditionHides))
    float MoveDuration = 4.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::Original", EditConditionHides))
    bool bPingPong = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Chase", meta = (ClampMin = "0.0", Units = "cm/s", EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer", EditConditionHides))
    float ChaseSpeed = 350.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Chase", meta = (ClampMin = "0.0", Units = "cm", EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer", EditConditionHides))
    float ChaseDetectionRange = 0.0f;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Obstacle|Trigger",
        meta = (EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer", EditConditionHides))
    TObjectPtr<ATriggerBox> ChaseTrigger = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Chase")
    TObjectPtr<class USoundBase> ChaseStartSound;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Obstacle|Trigger",
        meta = (EditCondition = "MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer", EditConditionHides))
    TObjectPtr<ATriggerBox> StopChaseTrigger = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Facing")
    bool bAutoFaceHorizontalMovement = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
    bool bStartActivated = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
    bool bHiddenUntilActivated = true;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Obstacle|Linked Actor")
    bool bHideLinkedActorUntilActivated = false;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Obstacle|Linked Actor",
        meta = (EditCondition = "bHideLinkedActorUntilActivated", EditConditionHides))
    TObjectPtr<AActor> LinkedActor = nullptr;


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

    UFUNCTION()
    void HandleChaseTriggerOverlap(AActor* OverlappedActor, AActor* OtherActor);

    UFUNCTION()
    void HandleStopChaseTriggerOverlap(AActor* OverlappedActor, AActor* OtherActor);


    void SetLinkedActorHidden(bool bShouldHideLinkedActor);
    void UpdateHorizontalFacing(const FVector& Direction);
    float GetInitialHorizontalDirection() const;
    void TickOriginalMovement(float DeltaTime);
    void TickChaseMovement(float DeltaTime);

    FVector StartLocation = FVector::ZeroVector;
    FVector TargetLocation = FVector::ZeroVector;
    FRotator InitialMeshRotation = FRotator::ZeroRotator;
    float InitialHorizontalDirection = 0.0f;

    float MoveElapsedTime = 0.0f;
    bool bMovingForward = true;
    bool bActivated = false;

};
