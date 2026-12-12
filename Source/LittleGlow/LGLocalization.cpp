#include "LGLocalization.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Misc/ConfigCacheIni.h"

void ULGLocalizationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    TextTable = LoadObject<UDataTable>(nullptr,
        TEXT("/Game/UI/Localization/DT_UIText.DT_UIText"));
    if (TextTable && TextTable->GetRowStruct() != FLGLocalizedTextRow::StaticStruct())
    {
        UE_LOG(LogTemp, Error, TEXT("DT_UIText must use LGLocalizedTextRow"));
        TextTable = nullptr;
    }
    FString Saved;
    if (GConfig->GetString(TEXT("Cosmos.Localization"), TEXT("Language"), Saved, GGameUserSettingsIni)
        && GetSupportedLanguages().Contains(Saved))
    {
        CurrentLanguage = Saved;
    }
}

TArray<FString> ULGLocalizationSubsystem::GetSupportedLanguages()
{
    return { TEXT("zh-Hant"), TEXT("en"), TEXT("ja") };
}

FText ULGLocalizationSubsystem::GetLanguageDisplayName(const FString& Language)
{
    if (Language == TEXT("zh-Hant")) return FText::FromString(TEXT("繁體中文"));
    if (Language == TEXT("ja")) return FText::FromString(TEXT("日本語"));
    return FText::FromString(TEXT("English"));
}

bool ULGLocalizationSubsystem::SetLanguage(const FString& Language)
{
    if (!GetSupportedLanguages().Contains(Language)) return false;
    if (CurrentLanguage == Language) return true;
    CurrentLanguage = Language;
    GConfig->SetString(TEXT("Cosmos.Localization"), TEXT("Language"), *CurrentLanguage, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    OnLanguageChanged.Broadcast();
    return true;
}

FText ULGLocalizationSubsystem::GetLocalizedText(FName Key) const
{
    const auto* Row = TextTable ? TextTable->FindRow<FLGLocalizedTextRow>(Key, TEXT("UI translation"), false) : nullptr;
    if (!Row) return FText::FromName(Key);
    const FString& Translation = CurrentLanguage == TEXT("zh-Hant") ? Row->TraditionalChinese
        : CurrentLanguage == TEXT("ja") ? Row->Japanese : Row->English;
    return FText::FromString(Translation.IsEmpty() ? Row->English : Translation);
}

void ULGLocalizationSubsystem::ApplyToWidget(UUserWidget* Widget) const
{
    if (!TextTable || !Widget || !Widget->WidgetTree) return;
    for (const FName Key : TextTable->GetRowNames())
    {
        const auto* Row = TextTable->FindRow<FLGLocalizedTextRow>(Key, TEXT("UI translation"), false);
        if (Row && !Row->WidgetName.IsNone())
        {
            if (auto* Label = Cast<UTextBlock>(Widget->WidgetTree->FindWidget(Row->WidgetName)))
            {
                Label->SetText(GetLocalizedText(Key));
            }
        }
    }
}
