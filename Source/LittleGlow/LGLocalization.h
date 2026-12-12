#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LGLocalization.generated.h"

class UUserWidget;

USTRUCT(BlueprintType)
struct LITTLEGLOW_API FLGLocalizedTextRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName WidgetName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString English;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString TraditionalChinese;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Japanese;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLGLanguageChanged);

UCLASS()
class LITTLEGLOW_API ULGLocalizationSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UPROPERTY(BlueprintAssignable, Category="Language")
    FLGLanguageChanged OnLanguageChanged;

    UFUNCTION(BlueprintPure, Category="Language")
    FString GetLanguage() const { return CurrentLanguage; }

    UFUNCTION(BlueprintPure, Category="Language")
    static TArray<FString> GetSupportedLanguages();

    UFUNCTION(BlueprintPure, Category="Language")
    static FText GetLanguageDisplayName(const FString& Language);

    UFUNCTION(BlueprintCallable, Category="Language")
    bool SetLanguage(const FString& Language);

    UFUNCTION(BlueprintPure, Category="Language")
    FText GetLocalizedText(FName Key) const;

    UFUNCTION(BlueprintCallable, Category="Language")
    void ApplyToWidget(UUserWidget* Widget) const;

private:
    UPROPERTY() TObjectPtr<UDataTable> TextTable;
    FString CurrentLanguage = TEXT("en");
};
