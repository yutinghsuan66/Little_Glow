#include "LGTitleWidget.h"
#include "LGVideoSettings.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "LGLocalization.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "GameFramework/GameUserSettings.h"

void UCosmosTitleWidget::PlayClickSound()
{
    if (ClickSound)
    {
        UGameplayStatics::PlaySound2D(this, ClickSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
    }
}

void UCosmosTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetIsFocusable(true);
    if (bPauseMenu)
    {
        if (TitleLogoFrame) TitleLogoFrame->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (NewGameButton)
    {
        NewGameButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        NewGameButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::NewGameClicked
        );
    }

    if (OptionsButton)
    {
        OptionsButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        OptionsButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::OptionsClicked
        );
    }

    if (QuitButton)
    {
        QuitButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        QuitButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::QuitClicked
        );
    }

    if (BackButton)
    {
        BackButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        BackButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::BackClicked
        );
    }

    if (ResolutionLeftButton)
    {
        ResolutionLeftButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        ResolutionLeftButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::ResolutionLeftClicked
        );
    }

    if (ResolutionRightButton)
    {
        ResolutionRightButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        ResolutionRightButton->OnClicked.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::ResolutionRightClicked
        );
    }

    if (W_VolumeSlider)
    {
        W_VolumeSlider->OnValueChanged.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::VolumeChanged
        );
    }

    if (W_SensitivitySlider)
    {
        W_SensitivitySlider->OnValueChanged.AddUniqueDynamic(
            this,
            &UCosmosTitleWidget::SensitivityChanged
        );
    }

    PopulateResolutions();
    if (LanguageLeftButton)
    {
        LanguageLeftButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        LanguageLeftButton->OnClicked.AddUniqueDynamic(this, &UCosmosTitleWidget::LanguageLeftClicked);
    }
    if (LanguageRightButton)
    {
        LanguageRightButton->OnPressed.AddUniqueDynamic(this, &UCosmosTitleWidget::PlayClickSound);
        LanguageRightButton->OnClicked.AddUniqueDynamic(this, &UCosmosTitleWidget::LanguageRightClicked);
    }
    if (auto* GI = GetGameInstance())
        if (auto* Localization = GI->GetSubsystem<ULGLocalizationSubsystem>())
            Localization->OnLanguageChanged.AddUniqueDynamic(this, &UCosmosTitleWidget::RefreshLanguageText);
    RefreshLanguageText();

    if (W_Menu)
    {
        W_Menu->SetVisibility(ESlateVisibility::Visible);
    }

    if (W_OptionsContainer)
    {
        W_OptionsContainer->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (W_Tutorial)
    {
        W_Tutorial->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (NewGameButton)
    {
        NewGameButton->SetKeyboardFocus();
    }
}

void UCosmosTitleWidget::PopulateResolutions()
{
    Resolutions = LGVideoSettings::GetChoices();
    const FIntPoint Current = LGVideoSettings::GetSelected();

    CurrentResolutionIndex = Resolutions.IndexOfByKey(Current);
    if (CurrentResolutionIndex == INDEX_NONE)
    {
        int64 BestDistance = MAX_int64;
        for (int32 Index = 0; Index < Resolutions.Num(); ++Index)
        {
            const int64 WidthDelta = Resolutions[Index].X - Current.X;
            const int64 HeightDelta = Resolutions[Index].Y - Current.Y;
            const int64 Distance = WidthDelta * WidthDelta + HeightDelta * HeightDelta;
            if (Distance < BestDistance)
            {
                BestDistance = Distance;
                CurrentResolutionIndex = Index;
            }
        }
    }

    if (ResolutionValueLabel && Resolutions.IsValidIndex(CurrentResolutionIndex))
    {
        const FIntPoint Resolution = Resolutions[CurrentResolutionIndex];
        ResolutionValueLabel->SetText(FText::FromString(FString::Printf(
            TEXT("%d x %d"), Resolution.X, Resolution.Y)));
    }
    if (ResolutionValueLabel && Resolutions.IsEmpty())
    {
        ResolutionValueLabel->SetText(FText::FromString(TEXT("—")));
    }
    if (ResolutionLeftButton)
    {
        ResolutionLeftButton->SetIsEnabled(Resolutions.Num() > 1);
    }
    if (ResolutionRightButton)
    {
        ResolutionRightButton->SetIsEnabled(Resolutions.Num() > 1);
    }
}

void UCosmosTitleWidget::NewGameClicked()
{
    if (W_Menu)
    {
        W_Menu->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (TitleLogoFrame)
    {
        TitleLogoFrame->SetVisibility(ESlateVisibility::Collapsed);
    }

    OnNewGame.Broadcast();
}

void UCosmosTitleWidget::OptionsClicked()
{
    OnOptions.Broadcast();
    SetOptionsVisible(true);
}

void UCosmosTitleWidget::QuitClicked()
{
    OnQuit.Broadcast();
}

void UCosmosTitleWidget::BackClicked()
{
    SetOptionsVisible(false);
}

void UCosmosTitleWidget::SetOptionsVisible(bool bVisible)
{
    bOptionsVisible = bVisible;
    if (W_Menu)
    {
        W_Menu->SetVisibility(
            bVisible
                ? ESlateVisibility::Collapsed
                : ESlateVisibility::Visible
        );
    }

    if (TitleLogoFrame)
    {
        TitleLogoFrame->SetVisibility(
            (bVisible || bPauseMenu)
                ? ESlateVisibility::Collapsed
                : ESlateVisibility::HitTestInvisible
        );
    }

    if (W_OptionsContainer)
    {
        W_OptionsContainer->SetVisibility(
            bVisible
                ? ESlateVisibility::Visible
                : ESlateVisibility::Collapsed
        );
    }

    UButton* FocusButton = bVisible ? BackButton.Get() : NewGameButton.Get();
    if (FocusButton)
    {
        FocusButton->SetKeyboardFocus();
    }
}

void UCosmosTitleWidget::ShowTutorial(bool bVisible)
{
    if (W_Menu)
    {
        W_Menu->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (TitleLogoFrame)
    {
        TitleLogoFrame->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (W_OptionsContainer)
    {
        W_OptionsContainer->SetVisibility(ESlateVisibility::Collapsed);
    }

    bTutorialVisible = bVisible;
    RefreshTutorialLayout();
}

void UCosmosTitleWidget::RefreshTutorialLayout()
{
    bool bJapanese = false;
    if (auto* GI = GetGameInstance())
        if (auto* Localization = GI->GetSubsystem<ULGLocalizationSubsystem>())
            bJapanese = Localization->GetLanguage() == TEXT("ja");
    const bool bUseJapaneseLayout = bJapanese && IsValid(W_Tutorial_JA);
    if (W_Tutorial)
        W_Tutorial->SetVisibility(bTutorialVisible && !bUseJapaneseLayout
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (W_Tutorial_JA)
        W_Tutorial_JA->SetVisibility(bTutorialVisible && bUseJapaneseLayout
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

namespace
{
    float SnapOptionsSlider(float Value)
    {
        return FMath::RoundToFloat(FMath::Clamp(Value, 0.0f, 1.0f) * 10.0f) / 10.0f;
    }

    void SetOptionsNumber(UWidgetTree* Tree, const FName Name, float Value)
    {
        if (UTextBlock* Label = Tree ? Cast<UTextBlock>(Tree->FindWidget(Name)) : nullptr)
        {
            Label->SetText(FText::AsNumber(FMath::RoundToInt(Value * 100.0f)));
        }
    }
}

void UCosmosTitleWidget::ConfigureSettings(float Volume, float Sensitivity)
{
    const float VolumeValue = SnapOptionsSlider(Volume);
    const float SensitivityValue = SnapOptionsSlider(Sensitivity - 0.5f);
    if (W_VolumeSlider)
    {
        W_VolumeSlider->SetValue(VolumeValue);
    }
    if (W_SensitivitySlider)
    {
        W_SensitivitySlider->SetValue(SensitivityValue);
    }
    SetOptionsNumber(WidgetTree, TEXT("VolumeValueLabel"), VolumeValue);
    SetOptionsNumber(WidgetTree, TEXT("SensitivityValueLabel"), SensitivityValue);
}

void UCosmosTitleWidget::VolumeChanged(float Value)
{
    const float SnappedValue = SnapOptionsSlider(Value);
    if (W_VolumeSlider)
    {
        W_VolumeSlider->SetValue(SnappedValue);
    }
    SetOptionsNumber(WidgetTree, TEXT("VolumeValueLabel"), SnappedValue);
    OnVolume.Broadcast(SnappedValue);
}

void UCosmosTitleWidget::SensitivityChanged(float Value)
{
    const float SnappedValue = SnapOptionsSlider(Value);
    if (W_SensitivitySlider)
    {
        W_SensitivitySlider->SetValue(SnappedValue);
    }
    SetOptionsNumber(WidgetTree, TEXT("SensitivityValueLabel"), SnappedValue);
    OnSensitivity.Broadcast(0.5f + SnappedValue);
}

void UCosmosTitleWidget::ResolutionLeftClicked()
{
    SetResolutionIndex(CurrentResolutionIndex - 1);
}

void UCosmosTitleWidget::ResolutionRightClicked()
{
    SetResolutionIndex(CurrentResolutionIndex + 1);
}

void UCosmosTitleWidget::SetResolutionIndex(int32 Index)
{
    if (Resolutions.IsEmpty())
    {
        return;
    }

    const int32 NewIndex = ((Index % Resolutions.Num()) + Resolutions.Num()) % Resolutions.Num();
    if (NewIndex == CurrentResolutionIndex)
    {
        return;
    }

    CurrentResolutionIndex = NewIndex;
    if (ResolutionValueLabel)
    {
        const FIntPoint Resolution = Resolutions[CurrentResolutionIndex];
        ResolutionValueLabel->SetText(FText::FromString(FString::Printf(
            TEXT("%d x %d"), Resolution.X, Resolution.Y)));
    }
    if (ResolutionLeftButton)
    {
        ResolutionLeftButton->SetIsEnabled(true);
    }
    if (ResolutionRightButton)
    {
        ResolutionRightButton->SetIsEnabled(true);
    }
    ApplyCurrentResolution();
}

void UCosmosTitleWidget::ApplyCurrentResolution()
{
    if (!Resolutions.IsValidIndex(CurrentResolutionIndex))
    {
        return;
    }

    if (GetWorld() && GetWorld()->IsGameWorld())
        LGVideoSettings::Apply(Resolutions[CurrentResolutionIndex], GetWorld());
}

void UCosmosTitleWidget::NativeDestruct()
{
    if (auto* GI = GetGameInstance())
        if (auto* Localization = GI->GetSubsystem<ULGLocalizationSubsystem>())
            Localization->OnLanguageChanged.RemoveDynamic(this, &UCosmosTitleWidget::RefreshLanguageText);
    Super::NativeDestruct();
}

void UCosmosTitleWidget::RefreshLanguageText()
{
    if (auto* GI = GetGameInstance())
    {
        if (auto* Localization = GI->GetSubsystem<ULGLocalizationSubsystem>())
        {
            Localization->ApplyToWidget(this);
            if (bPauseMenu)
            {
                if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("NewGameText")))) Label->SetText(Localization->GetLocalizedText(TEXT("Pause_Resume")));
                if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("QuitText")))) Label->SetText(Localization->GetLocalizedText(TEXT("Pause_ReturnToTitle")));
            }

            for (const TCHAR* Name : {TEXT("HoldHintText"), TEXT("SpaceHintText"), TEXT("MouseHintText"), TEXT("MouseHintText_1")})
            {
                UTextBlock* Source = Cast<UTextBlock>(GetWidgetFromName(FName(Name)));
                UTextBlock* Japanese = Cast<UTextBlock>(GetWidgetFromName(FName(*(FString(Name) + TEXT("_JA")))));
                if (Source && Japanese) Japanese->SetText(Source->GetText());
            }
            RefreshTutorialLayout();
            if (LanguageValueLabel)
                LanguageValueLabel->SetText(ULGLocalizationSubsystem::GetLanguageDisplayName(Localization->GetLanguage()));
        }
    }
}

void UCosmosTitleWidget::ChangeLanguage(int32 Delta)
{
    if (auto* GI = GetGameInstance())
    {
        if (auto* Localization = GI->GetSubsystem<ULGLocalizationSubsystem>())
        {
            const TArray<FString> Languages = ULGLocalizationSubsystem::GetSupportedLanguages();
            const int32 Count = Languages.Num();
            if (!Count) return;
            const int32 Current = FMath::Max(0, Languages.IndexOfByKey(Localization->GetLanguage()));
            Localization->SetLanguage(Languages[((Current + Delta) % Count + Count) % Count]);
        }
    }
}

void UCosmosTitleWidget::LanguageLeftClicked() { ChangeLanguage(-1); }
void UCosmosTitleWidget::LanguageRightClicked() { ChangeLanguage(1); }

FReply UCosmosTitleWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (bPauseMenu && Event.GetKey() == EKeys::Escape)
    {
        if (bOptionsVisible) SetOptionsVisible(false);
        else OnNewGame.Broadcast();
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}

void UCosmosTitleWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    if (!IsInViewport()) return;
    const FVector2D View = UWidgetLayoutLibrary::GetViewportSize(this);
    const float DPI = UWidgetLayoutLibrary::GetViewportScale(this);
    if (View.X <= 0 || View.Y <= 0 || DPI <= 0) return;
    const FVector2D Size = LGVideoSettings::FitContent(View, LGVideoSettings::GetAspectRatio());
    SetAlignmentInViewport(FVector2D::ZeroVector);
    SetDesiredSizeInViewport(Size / DPI);
    SetPositionInViewport((View - Size) * .5f / DPI, false);
}
