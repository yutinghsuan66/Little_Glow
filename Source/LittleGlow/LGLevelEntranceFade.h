#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGLevelEntranceFade.generated.h"

UCLASS()
class LITTLEGLOW_API ALGLevelEntranceFade : public AActor
{
    GENERATED_BODY()

public:
    ALGLevelEntranceFade();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Transition|Gameplay")
    bool bWaitForStartInput = true;

    float GetStartInputDelay() const { return FMath::Max(0.f, FadeInDuration); }

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Transition|Visual", meta = (ClampMin = "0.0", Units = "s"))
    float FadeInDuration = 1.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Transition|Audio", meta = (ClampMin = "0.0", Units = "s"))
    float AudioFadeInDuration = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Transition|Audio", meta = (ClampMin = "0.0", Units = "s"))
    float SilenceDuration = 0.3f;

private:
    void UpdateAudioVolume(float Volume);

    float ElapsedTime = 0.0f;
    float TargetAudioVolume = 1.0f;
};
