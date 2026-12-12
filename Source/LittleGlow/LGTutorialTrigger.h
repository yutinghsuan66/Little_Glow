#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGTutorialTrigger.generated.h"
class UBoxComponent;
class UPrimitiveComponent;
class UUserWidget;
class ASpaceLightPawn;

UCLASS(meta=(DisplayName="LG Tutorial Trigger"))
class LITTLEGLOW_API ALGTutorialTrigger : public AActor
{
    GENERATED_BODY()
public:
    ALGTutorialTrigger();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> TriggerBox;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    TSoftClassPtr<UUserWidget> TutorialWidgetClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    FName TutorialTextKey = TEXT("Tutorial_LightRefill");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial", meta=(ClampMin="0", Units="s"))
    float FadeInDuration = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial", meta=(ClampMin="0", Units="s"))
    float DisplayDuration = 3.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial", meta=(ClampMin="0", Units="s"))
    float FadeOutDuration = 1.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    bool bTriggerOnce = true;
private:
    UPROPERTY(Transient) TObjectPtr<UUserWidget> ActiveWidget;
    float Elapsed = 0.0f;
    bool bHasTriggered = false;
    bool bWaitingForExit = false;
    bool IsPawnInside(const ASpaceLightPawn* Pawn) const;
    void TryShowTutorial(ASpaceLightPawn* Pawn);
    UFUNCTION()
    void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);
    UFUNCTION() void RefreshLanguageText();
    void CloseTutorial();
};
