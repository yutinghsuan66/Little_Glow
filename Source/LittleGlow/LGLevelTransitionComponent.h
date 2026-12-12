#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LGLevelTransitionComponent.generated.h"

UCLASS(ClassGroup=(Cosmos), meta=(BlueprintSpawnableComponent))
class LITTLEGLOW_API ULGLevelTransitionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    ULGLevelTransitionComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Level Transition")
    FName DestinationLevel = TEXT("L_Ending");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Level Transition|Visual", meta=(ClampMin="0.0", Units="s"))
    float FadeOutDuration = 0.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Level Transition|Visual", meta=(ClampMin="0.0", Units="s"))
    float BlackScreenDelay = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Level Transition|Audio", meta=(ClampMin="0.0", Units="s"))
    float AudioFadeOutDuration = 0.8f;

    UFUNCTION(BlueprintCallable, Category="Level Transition")
    void StartTransition();

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    void SetMasterVolume(float Value);
    void LoadDestination();

    bool bTransitionStarted = false;
    float Elapsed = 0.0f;
    float StartingVolume = 1.0f;
    FTimerHandle OpenLevelTimer;
};
