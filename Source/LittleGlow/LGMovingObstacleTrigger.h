#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGMovingObstacleTrigger.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class ALGMovingAnimatedObstacle;

UCLASS()
class LITTLEGLOW_API ALGMovingObstacleTrigger : public AActor
{
    GENERATED_BODY()

public:
    ALGMovingObstacleTrigger();

    UFUNCTION(BlueprintCallable, Category = "Trigger")
    void ResetTrigger();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Trigger")
    TArray<TObjectPtr<ALGMovingAnimatedObstacle>> TargetObstacles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger")
    bool bTriggerOnlyOnce = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<class USoundBase> ActivationSound;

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

    bool bTriggered = false;
};
