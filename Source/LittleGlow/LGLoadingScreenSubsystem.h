#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "RenderCommandFence.h"
#include "LGLoadingScreenSubsystem.generated.h"
class SWidget;
class UGameViewportClient;

UCLASS()
class LITTLEGLOW_API ULGLoadingScreenSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void BeginLoading();
    UFUNCTION(BlueprintPure, Category="Loading")
    bool IsLoading() const { return bLoading; }
private:
    void PreLoad(const FString& Map);
    void HandlePostLoadMap(UWorld* World);
    bool TickLoading(float DeltaTime);
    void AttachCover();
    void RemoveCover();
    TSharedPtr<SWidget> Cover;
    TWeakObjectPtr<UGameViewportClient> CoveredViewport;
    TWeakObjectPtr<UWorld> LoadedWorld;
    FDelegateHandle PreHandle, PostHandle;
    FTSTicker::FDelegateHandle TickHandle;
    FRenderCommandFence ReadyFence;
    bool bLoading = true;
    bool bFencePending = false;
    int32 ReadyFrames = 0;
    bool bAwaitingPostLoad = false;
    bool bStreamingPrimed = false;
    float StableReadySeconds = 0.f;
};
