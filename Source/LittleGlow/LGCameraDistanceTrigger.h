#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGCameraDistanceTrigger.generated.h"

class ASpaceLightPawn;
class ALGDoubleSlidingDoorTrigger;
class UBoxComponent;
class UPrimitiveComponent;
class USpringArmComponent;
class UCameraComponent;
class USoundBase;

UCLASS()
class LITTLEGLOW_API ALGCameraDistanceTrigger : public AActor
{
    GENERATED_BODY()

public:
    ALGCameraDistanceTrigger();

    virtual void Tick(float DeltaTime) override;
    void ApplyToPawn(ASpaceLightPawn* Pawn, bool bImmediate, bool bRecordCheckpoint);
    void CancelCameraBlend();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Checkpoint",
        meta = (DisplayName = "Use As Checkpoint"))
    bool bUseAsCheckpoint = true;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Checkpoint",
        meta = (DisplayName = "Door To Open On Start",
            ToolTip = "Open this door fully when starting or respawning at this checkpoint."))
    TObjectPtr<ALGDoubleSlidingDoorTrigger> DoorToOpenOnStart;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Audio|Area")
    TObjectPtr<USoundBase> AreaBackgroundSound;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera",
        meta = (ClampMin = "0.0", Units = "cm"))
    float TargetCameraDistance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera",
        meta = (ClampMin = "0.0", Units = "s"))
    float BlendTime = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera",
        meta = (DisplayName = "Keep Player Screen Position",
            ToolTip = "Scale the camera offset during zoom to keep the player at the same position on screen."))
    bool bKeepPlayerScreenPosition = true;

private:
    UFUNCTION()
    void HandleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    void StartCameraBlend(AActor* PlayerActor, bool bImmediate = false);
    void ApplyCameraDistance(float Distance);

    TWeakObjectPtr<USpringArmComponent> ActiveSpringArm;
    TWeakObjectPtr<UCameraComponent> ActiveCamera;
    FVector BlendStartCameraLocation = FVector::ZeroVector;
    FVector CameraOffsetPerDistance = FVector::ZeroVector;
    float BlendStartDistance = 1000.0f;
    float BlendElapsed = 0.0f;
    bool bBlending = false;
};
