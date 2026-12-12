#include "LGLoadingScreenSubsystem.h"
#include "LGTitleFlow.h"
#include "LGSpaceLightPawn.h"
#include "LGForegroundCompositor.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "MoviePlayer.h"
#include "ContentStreaming.h"
#include "Engine/StreamableRenderAsset.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
TSharedRef<SWidget> MakeLoadingBlack()
{
    return SNew(SBorder).Padding(0)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor::Black);
}
}
void ULGLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    PreHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &ULGLoadingScreenSubsystem::PreLoad);
    PostHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULGLoadingScreenSubsystem::HandlePostLoadMap);
    TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULGLoadingScreenSubsystem::TickLoading));
}
void ULGLoadingScreenSubsystem::Deinitialize()
{
    FCoreUObjectDelegates::PreLoadMap.Remove(PreHandle);
    FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostHandle);
    FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
    RemoveCover();
    Super::Deinitialize();
}
void ULGLoadingScreenSubsystem::AttachCover()
{
    UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
    if (!Viewport || CoveredViewport.Get() == Viewport) return;
    RemoveCover();
    Cover = MakeLoadingBlack();
    Viewport->AddViewportWidgetContent(Cover.ToSharedRef(), MAX_int32 - 1);
    CoveredViewport = Viewport;
}
void ULGLoadingScreenSubsystem::RemoveCover()
{
    if (CoveredViewport.IsValid() && Cover)
        CoveredViewport->RemoveViewportWidgetContent(Cover.ToSharedRef());
    CoveredViewport.Reset();
    Cover.Reset();
}
void ULGLoadingScreenSubsystem::BeginLoading()
{
    bLoading = true;
    ReadyFrames = 0;
    bFencePending = false;
    bAwaitingPostLoad = false;
    bStreamingPrimed = false;
    StableReadySeconds = 0.f;
    LoadedWorld.Reset();
    AttachCover();
}
void ULGLoadingScreenSubsystem::PreLoad(const FString& Map)
{
    if (IsRunningCommandlet()) return;
    BeginLoading();
    bAwaitingPostLoad = true;
    if (IsMoviePlayerEnabled() && GetMoviePlayer())
    {
        FLoadingScreenAttributes Screen;
        Screen.bAutoCompleteWhenLoadingCompletes = true;
        Screen.bWaitForManualStop = false;
        Screen.WidgetLoadingScreen = MakeLoadingBlack();
        GetMoviePlayer()->SetupLoadingScreen(Screen);
    }
}
void ULGLoadingScreenSubsystem::HandlePostLoadMap(UWorld* World)
{
    if (World && World->GetGameInstance() == GetGameInstance())
    {
        LoadedWorld = World;
        bAwaitingPostLoad = false;
        bStreamingPrimed = false;
        StableReadySeconds = 0.f;
    }
}
bool ULGLoadingScreenSubsystem::TickLoading(float DeltaTime)
{
    if (!bLoading || IsRunningCommandlet()) return true;
    AttachCover();
    if (bAwaitingPostLoad) { return true; }
    UWorld* World = GetGameInstance()->GetWorld();
    if (!World || !World->IsGameWorld() || !World->HasBegunPlay() || IsAsyncLoading())
    { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
    if (!LoadedWorld.IsValid()) LoadedWorld = World;
    if (LoadedWorld.Get() != World) { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
    if (UWorldPartitionSubsystem* Partition = World->GetSubsystem<UWorldPartitionSubsystem>())
        if (!Partition->IsAllStreamingCompleted()) { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
#if WITH_EDITOR
    if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0)
    { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
#endif
    APlayerController* PC = World->GetFirstPlayerController();
    ASpaceLightPawn* Dog = PC ? Cast<ASpaceLightPawn>(PC->GetPawn()) : nullptr;
    UCosmosTitleFlow* Flow = Dog ? Dog->FindComponentByClass<UCosmosTitleFlow>() : nullptr;
    UCameraComponent* Camera = Dog ? Dog->FindComponentByClass<UCameraComponent>() : nullptr;
    if (!PC || !Dog || !Camera || !Flow || !Flow->IsOpeningReadyForDisplay()
        || PC->GetViewTarget() != Dog || !PC->PlayerCameraManager
        || !PC->PlayerCameraManager->GetCameraLocation().Equals(Camera->GetComponentLocation(), 1.f))
    { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
    for (TActorIterator<ALGForegroundCompositor> It(World); It; ++It)
        if (!It->IsReadyForDisplay()) { ReadyFrames = 0; StableReadySeconds = 0.f; bFencePending = false; return true; }
    FStreamingManagerCollection& Streaming = IStreamingManager::Get();
    const bool bUsesRenderStreaming =
        Streaming.IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::Texture) ||
        Streaming.IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::StaticMesh) ||
        Streaming.IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::SkeletalMesh);
    IRenderAssetStreamingManager* RenderStreaming = bUsesRenderStreaming
        ? &Streaming.GetRenderAssetStreamingManager() : nullptr;
    if (!bStreamingPrimed)
    {
        if (RenderStreaming) RenderStreaming->StreamAllResources(3.f);
        bStreamingPrimed = true;
        StableReadySeconds = 0.f;
        return true;
    }
    const bool bRenderAssetsPending = RenderStreaming &&
        RenderStreaming->GetNumWantingResources() > 0;
    if (bRenderAssetsPending)
    {
        StableReadySeconds = 0.f;
        ReadyFrames = 0;
        bFencePending = false;
        return true;
    }
    StableReadySeconds += FMath::Min(DeltaTime, 0.1f);
    if (StableReadySeconds < 0.75f) return true;
    if (++ReadyFrames < 3) return true;
    if (!bFencePending) { ReadyFence.BeginFence(); bFencePending = true; return true; }
    if (!ReadyFence.IsFenceComplete()) return true;
    RemoveCover();
    bLoading = false;
    UE_LOG(LogTemp, Log, TEXT("Loading cover released: world, camera, captures and render streaming ready (%s)"), *World->GetName());
    return true;
}
