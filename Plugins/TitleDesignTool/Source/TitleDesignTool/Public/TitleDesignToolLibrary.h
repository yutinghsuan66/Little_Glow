#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "TitleDesignToolLibrary.generated.h"

class UWidgetBlueprint;

UCLASS()
class TITLEDESIGNTOOL_API UTitleDesignToolLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Dog Animation")
    static FString ConfigureDogSwimming(bool bApply = false);

    UFUNCTION(BlueprintCallable, Category="Title Design Tool")
    static bool EnsureTutorialCanvas(UWidgetBlueprint* Blueprint);

    UFUNCTION(BlueprintCallable, Category="Title Design Tool")
    static bool ApplyLittleGlowLogo();

    UFUNCTION(BlueprintCallable, Category="Title Design Tool")
    static bool AddTitleStarTwinkleAnimation();
};
