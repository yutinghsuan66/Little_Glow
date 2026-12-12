#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGEndingSleepTrigger.generated.h"
class UBoxComponent;
class ATargetPoint;
class ASpaceLightPawn;
class UUserWidget;

UCLASS()
class LITTLEGLOW_API ALGEndingSleepTrigger : public AActor
{
    GENERATED_BODY()
public:
    ALGEndingSleepTrigger();
    virtual void Tick(float DeltaTime) override;
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> TriggerBox;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Ending")
    TObjectPtr<ATargetPoint> FloatTarget;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Ending", meta=(DisplayName="Landing Target"))
    TObjectPtr<ATargetPoint> SleepTarget;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending", meta=(ClampMin="0.01", Units="s"))
    float FloatDuration = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending", meta=(ClampMin="0.01", Units="s"))
    float DescentDuration = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending", meta=(Units="cm", ToolTip="Place Landing Target on the floor. This height positions the pawn origin above it."))
    float LandingHeight = 50.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending|Title")
    TSoftClassPtr<UUserWidget> EndingTitleWidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(TEXT("/Game/UI/WBP_EndingTitleScreen.WBP_EndingTitleScreen_C")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending|Title", meta=(ClampMin="0.0", Units="s"))
    float TitleDelay = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending|Title", meta=(ClampMin="0.0", Units="s", ToolTip="Seconds from the start of the black screen before Space can return to the main title."))
    float ReturnInputDelay = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending|Title")
    TSoftObjectPtr<UWorld> ReturnToTitleLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Level/L_Game.L_Game")));
private:
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> EndingTitleWidget;
    bool ShowEndingTitleScreen();
    UFUNCTION()
    void HandleOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
    TWeakObjectPtr<ASpaceLightPawn> ActivePawn;
    FVector StartLocation, FloatLocation, LandLocation;
    float Elapsed=0.f;
    int32 Phase=0;
};
