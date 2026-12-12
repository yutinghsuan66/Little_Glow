#include "LGLevelTransitionComponent.h"

#include "LGTitleFlow.h"
#include "LGSpaceLightPawn.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ULGLevelTransitionComponent::ULGLevelTransitionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void ULGLevelTransitionComponent::SetMasterVolume(float Value)
{
    if (UWorld* World = GetWorld())
    {
        if (FAudioDeviceHandle Audio = World->GetAudioDevice())
        {
            Audio->SetTransientPrimaryVolume(FMath::Clamp(Value, 0.0f, 1.0f));
        }
    }
}

void ULGLevelTransitionComponent::StartTransition()
{
    if (bTransitionStarted || DestinationLevel.IsNone() || !GetWorld()) return;

    if (ASpaceLightPawn* Dog = Cast<ASpaceLightPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
        Dog->BeginLevelTransition();
    bTransitionStarted = true;
    Elapsed = 0.0f;

    const UCosmosPreferences* Preferences = Cast<UCosmosPreferences>(
        UGameplayStatics::LoadGameFromSlot(TEXT("CosmosPreferences"), 0));
    StartingVolume = Preferences ? FMath::Clamp(Preferences->Volume, 0.0f, 1.0f) : 1.0f;

    const float VideoSeconds = FMath::Max(0.0f, FadeOutDuration);
    const float AudioSeconds = FMath::Max(0.0f, AudioFadeOutDuration);
    const float DelaySeconds = FMath::Max(0.0f, BlackScreenDelay);

    if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
    {
        Camera->StartCameraFade(0.0f, 1.0f, VideoSeconds, FLinearColor::Black, false, true);
    }

    if (AudioSeconds <= KINDA_SMALL_NUMBER) SetMasterVolume(0.0f);
    else SetComponentTickEnabled(true);

    const float TotalSeconds = FMath::Max(VideoSeconds, AudioSeconds) + DelaySeconds;
    if (TotalSeconds <= KINDA_SMALL_NUMBER) LoadDestination();
    else GetWorld()->GetTimerManager().SetTimer(OpenLevelTimer, this,
        &ULGLevelTransitionComponent::LoadDestination, TotalSeconds, false);
}

void ULGLevelTransitionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bTransitionStarted) return;

    Elapsed += DeltaTime;
    const float Duration = FMath::Max(0.0f, AudioFadeOutDuration);
    const float Alpha = Duration > KINDA_SMALL_NUMBER
        ? FMath::Clamp(Elapsed / Duration, 0.0f, 1.0f) : 1.0f;
    SetMasterVolume(StartingVolume * (1.0f - FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f)));
    if (Alpha >= 1.0f) SetComponentTickEnabled(false);
}

void ULGLevelTransitionComponent::LoadDestination()
{
    SetMasterVolume(0.0f);
    SetComponentTickEnabled(false);
    UGameplayStatics::OpenLevel(this, DestinationLevel);
}
