#pragma once
#include "CoreMinimal.h"
class UWorld;
namespace LGVideoSettings
{
    TArray<FIntPoint> GetChoices();
    FIntPoint GetSelected();
    float GetAspectRatio();
    FVector2D FitContent(FVector2D Available, float AspectRatio);
    void Apply(FIntPoint Resolution, UWorld* World);
    void Initialize(UWorld* World);
}
