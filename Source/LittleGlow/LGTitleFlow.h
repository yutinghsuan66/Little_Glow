#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "LGTitleFlow.generated.h"

class UCameraComponent;
class UCosmosTitleWidget;
class USceneComponent;

UCLASS()
class LITTLEGLOW_API UCosmosPreferences : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY()
    float Volume = 1.0f;

    UPROPERTY()
    float Sensitivity = 1.0f;

    UPROPERTY()
    bool bVideoSettingsInitialized = false;

};

UENUM(BlueprintType)
enum class ECosmosOpeningPhase : uint8
{
    Title,
    Entering,
    Tutorial,
    Playing
};

UCLASS(ClassGroup = (Cosmos), meta = (BlueprintSpawnableComponent))
class LITTLEGLOW_API UCosmosTitleFlow : public UActorComponent
{
    GENERATED_BODY()

public:
    UCosmosTitleFlow();

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Opening")
    bool EnableTitleScreen = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Opening",
        meta = (ClampMin = "0.1", Units = "s")
    )
    float EntranceDuration = 4.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadWrite,
        Category = "Opening|UI"
    )
    TSubclassOf<UCosmosTitleWidget> TitleWidgetClass;

    UPROPERTY(
        VisibleInstanceOnly,
        BlueprintReadOnly,
        Category = "Opening"
    )
    ECosmosOpeningPhase Phase = ECosmosOpeningPhase::Title;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pause|UI")
    TSubclassOf<UCosmosTitleWidget> PauseWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pause")
    TSoftObjectPtr<UWorld> PauseReturnToTitleLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Level/L_Game.L_Game")));

    void TogglePause();
    bool IsPauseMenuOpen() const { return PauseMenu != nullptr; }
    bool HandleStartInput();
    bool IsOpeningReadyForDisplay() const;
    float GetSensitivity() const;

    bool IsBlockingMovement() const
    {
        return EnableTitleScreen &&
            Phase != ECosmosOpeningPhase::Playing;
    }

    bool IsBlockingLight() const
    {
        return EnableTitleScreen &&
            (
                Phase == ECosmosOpeningPhase::Title ||
                Phase == ECosmosOpeningPhase::Entering
            );
    }

private:
    void InitializeOpening();
    void EnsurePreferences();
    void ResumeGame();
    void PauseReturnToTitle();
    UPROPERTY(Transient)
    TObjectPtr<UCosmosTitleWidget> PauseMenu;
    bool bMouseCursorBeforePause = false;
    void RestoreGameplayStateIfTitleUnavailable();
    void UpdateDogVisibility(bool bVisible);

    void NewGame();
    void OpenOptions();
    void Quit();

    void SetVolume(float Value);
    void SetSensitivity(float Value);
    void SavePreferences();

    UPROPERTY(Transient)
    TObjectPtr<UCosmosTitleWidget> Menu;

    UPROPERTY(Transient)
    TObjectPtr<UCosmosPreferences> Preferences;

    UPROPERTY(Transient)
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> CameraParent;

    FName CameraSocket;
    FTransform CameraRelative;
    FTransform Start;
    FVector Entrance = FVector::ZeroVector;

    float EntranceTime = 0.0f;
    bool bInitialized = false;
    bool bOriginalCollision = true;
};
