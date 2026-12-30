#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGEnvironmentManager.generated.h"

USTRUCT(BlueprintType)
struct FEnvironmentGroup
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    FName GroupName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    TArray<TObjectPtr<AActor>> Actors;
};

UCLASS()
class LITTLEGLOW_API ALGEnvironmentManager : public AActor
{
    GENERATED_BODY()

public:
    ALGEnvironmentManager();

    UFUNCTION(BlueprintCallable, Category = "Environment")
    void SetActiveEnvironment(FName EnvironmentName);

    UFUNCTION(BlueprintCallable, Category = "Environment")
    void ResetToInitialEnvironment();

    UFUNCTION(BlueprintPure, Category = "Environment")
    FName GetActiveEnvironment() const { return CurrentEnvironment; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    TArray<FEnvironmentGroup> EnvironmentGroups;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment")
    FName InitialEnvironment = NAME_None;

private:
    void BuildDecorationBatches();
    void ApplyEnvironmentVisibility(FName ActiveEnvironmentName);

    FName CurrentEnvironment = NAME_None;
};
