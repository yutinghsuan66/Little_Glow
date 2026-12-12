#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGAutoDescendTrigger.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class ATargetPoint;

UENUM(BlueprintType)
enum class ELGDescentTravelDirection : uint8
{
    KeepCurrent UMETA(DisplayName = "Keep Current"),
    Left UMETA(DisplayName = "Left (-X)"),
    Right UMETA(DisplayName = "Right (+X)")
};

UCLASS(meta = (DisplayName = "LG Auto Descend Trigger"))
class LITTLEGLOW_API ALGAutoDescendTrigger : public AActor
{
    GENERATED_BODY()

public:
    ALGAutoDescendTrigger();
    void ResetAfterRespawn();

    UFUNCTION(BlueprintCallable, Category = "Auto Descent")
    void ResetTrigger();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Auto Descent")
    TObjectPtr<ATargetPoint> DescentTarget;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (ClampMin = "1.0", Units = "cm", DisplayName = "Descent Distance"))
    float DescentDistance = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (ClampMin = "0.01", Units = "s", DisplayName = "Descent Duration"))
    float DescentDuration = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (DisplayName = "Dog Rotation Offset",
            ToolTip = "Rotate only the dog during descent, relative to its starting orientation. Pitch tilts, Yaw turns, Roll banks; the camera is unchanged."))
    FRotator DogRotationOffset = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (ToolTip = "Direction after descent. Left/Right automatically turn the dog and light, then add Dog Rotation Offset for extra facing adjustment. All three offset axes apply."))
    ELGDescentTravelDirection DirectionAfterDescent = ELGDescentTravelDirection::KeepCurrent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (DisplayName = "Hide Light During Descent"))
    bool bHideLightDuringDescent = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent",
        meta = (DisplayName = "Stop At Destination",
            ToolTip = "Stay at the destination until player movement input. If disabled, immediately resume normal gameplay movement."))
    bool bStopAtDestination = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent")
    bool bTriggerOnlyOnce = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Descent")
    bool bResetOnRespawn = true;

private:
    UFUNCTION()
    void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    bool bTriggered = false;
};
