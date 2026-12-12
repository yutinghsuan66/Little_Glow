#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGEnvironmentTransitionTrigger.generated.h"

class UBoxComponent;
class ALGEnvironmentManager;

UCLASS()
class LITTLEGLOW_API ALGEnvironmentTransitionTrigger : public AActor
{
    GENERATED_BODY()

public:
    ALGEnvironmentTransitionTrigger();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Environment")
    TObjectPtr<ALGEnvironmentManager> EnvironmentManager;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    FName TargetEnvironment = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    bool bTriggerOnlyOnce = true;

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
