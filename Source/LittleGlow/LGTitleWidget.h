#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LGTitleWidget.generated.h"

class USoundBase;
class UButton;
class USlider;
class UTextBlock;
class UVerticalBox;
class UWidget;

DECLARE_MULTICAST_DELEGATE(FCosmosMenuAction);
DECLARE_MULTICAST_DELEGATE_OneParam(FCosmosSettingAction, float);

UCLASS()
class LITTLEGLOW_API UCosmosTitleWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    FCosmosMenuAction OnNewGame;
    FCosmosMenuAction OnOptions;
    FCosmosMenuAction OnQuit;
    FCosmosSettingAction OnVolume;
    FCosmosSettingAction OnSensitivity;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu")
    bool bPauseMenu = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<USoundBase> ClickSound;

    UFUNCTION(BlueprintCallable, Category = "Audio")
    void PlayClickSound();

    void ConfigureSettings(float Volume, float Sensitivity);
    void SetOptionsVisible(bool bVisible);
    void ShowTutorial(bool bVisible);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    bool bOptionsVisible = false;
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UVerticalBox> W_Menu;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UVerticalBox> W_OptionsContainer;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UVerticalBox> W_Tutorial;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UVerticalBox> W_Tutorial_JA;
    bool bTutorialVisible = false;
    void RefreshTutorialLayout();

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<USlider> W_VolumeSlider;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<USlider> W_SensitivitySlider;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> VolumeLabel;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> SensitivityLabel;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> ResolutionValueLabel;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> ResolutionLeftButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> ResolutionRightButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> NewGameButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> OptionsButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> QuitButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BackButton;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> TitleLogoFrame;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> LanguageLeftButton;
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> LanguageRightButton;
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> LanguageValueLabel;

    UFUNCTION() void LanguageLeftClicked();
    UFUNCTION() void LanguageRightClicked();
    UFUNCTION() void RefreshLanguageText();
    void ChangeLanguage(int32 Delta);

    TArray<FIntPoint> Resolutions;
    int32 CurrentResolutionIndex = INDEX_NONE;

    void PopulateResolutions();
    void SetResolutionIndex(int32 Index);
    void ApplyCurrentResolution();

    UFUNCTION()
    void NewGameClicked();

    UFUNCTION()
    void OptionsClicked();

    UFUNCTION()
    void QuitClicked();

    UFUNCTION()
    void BackClicked();

    UFUNCTION()
    void VolumeChanged(float Value);

    UFUNCTION()
    void SensitivityChanged(float Value);

    UFUNCTION()
    void ResolutionLeftClicked();

    UFUNCTION()
    void ResolutionRightClicked();
};
