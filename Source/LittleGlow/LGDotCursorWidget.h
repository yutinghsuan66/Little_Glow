#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LGDotCursorWidget.generated.h"

class UImage;

UCLASS()
class LITTLEGLOW_API ULGDotCursorWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cursor", meta=(ClampMin="0.05", ClampMax="1.0"))
    float TrailDuration = 0.22f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cursor", meta=(ClampMin="1.0", ClampMax="20.0"))
    float TrailSpacing = 3.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cursor", meta=(ClampMin="0.0", ClampMax="1.0"))
    float TrailOpacity = 0.5f;
protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
    struct FTrailPoint { FVector2D Position; double Time; };
    TArray<FTrailPoint> Points;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> TrailImages;
    FVector2D LastPosition = FVector2D::ZeroVector;
    double LastTickTime = 0.0;
    bool bHasPosition = false;
};
