#include "LGLevelEntranceFade.h"

#include "LGTitleFlow.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ALGLevelEntranceFade::ALGLevelEntranceFade()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ALGLevelEntranceFade::UpdateAudioVolume(float Volume)
{
    if (GetWorld())
    {
        if (FAudioDeviceHandle Audio = GetWorld()->GetAudioDevice())
        {
            Audio->SetTransientPrimaryVolume(FMath::Clamp(Volume, 0.0f, 1.0f));
        }
    }
}

void ALGLevelEntranceFade::BeginPlay()
{
    Super::BeginPlay();

    const UCosmosPreferences* Preferences = Cast<UCosmosPreferences>(
        UGameplayStatics::LoadGameFromSlot(TEXT("CosmosPreferences"), 0));
    TargetAudioVolume = Preferences ? FMath::Clamp(Preferences->Volume, 0.0f, 1.0f) : 1.0f;
    ElapsedTime = 0.0f;
    UpdateAudioVolume(0.0f);

    if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
    {
        Camera->StartCameraFade(1.0f, 0.0f, FMath::Max(0.0f, FadeInDuration),
            FLinearColor::Black, false, false);
    }
}

void ALGLevelEntranceFade::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ElapsedTime += DeltaSeconds;

    const float WaitSeconds = FMath::Max(0.0f, SilenceDuration);
    const float FadeSeconds = FMath::Max(0.0f, AudioFadeInDuration);
    const float AudioElapsed = FMath::Max(0.0f, ElapsedTime - WaitSeconds);
    const float Alpha = FadeSeconds > KINDA_SMALL_NUMBER
        ? FMath::Clamp(AudioElapsed / FadeSeconds, 0.0f, 1.0f)
        : (ElapsedTime >= WaitSeconds ? 1.0f : 0.0f);

    UpdateAudioVolume(TargetAudioVolume * FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f));
    if (Alpha >= 1.0f) SetActorTickEnabled(false);
}
