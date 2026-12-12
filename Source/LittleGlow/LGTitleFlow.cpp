#include "LGTitleFlow.h"
#include "LGVideoSettings.h"
#include "LGLoadingScreenSubsystem.h"
#include "Engine/GameInstance.h"

#include "LGTitleWidget.h"
#include "LGSpaceLightPawn.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/ConstructorHelpers.h"

#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

UCosmosTitleFlow::UCosmosTitleFlow()
{
    static ConstructorHelpers::FClassFinder<UCosmosTitleWidget> PauseBP(TEXT("/Game/UI/WBP_PauseMenu"));
    if (PauseBP.Succeeded()) PauseWidgetClass = PauseBP.Class;
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

float UCosmosTitleFlow::GetSensitivity() const
{
    return Preferences ? Preferences->Sensitivity : 1.0f;
}

void UCosmosTitleFlow::InitializeOpening()
{
    EnsurePreferences();

    APawn* PawnOwner = Cast<APawn>(GetOwner());
    if (!PawnOwner)
    {
        Phase = ECosmosOpeningPhase::Playing;
        return;
    }

    APlayerController* PC =
        Cast<APlayerController>(PawnOwner->GetController());

    if (!PC || !PC->IsLocalController()) return;
    if (!EnableTitleScreen)
    {
        bInitialized = true;
        Phase = ECosmosOpeningPhase::Playing;
        return;
    }
    bInitialized = true;

    Start = GetOwner()->GetActorTransform();
    bOriginalCollision = GetOwner()->GetActorEnableCollision();
    GetOwner()->SetActorEnableCollision(false);

    Camera = GetOwner()->FindComponentByClass<UCameraComponent>();


    if (Camera)
    {
        CameraParent = Camera->GetAttachParent();
        CameraSocket = Camera->GetAttachSocketName();
        CameraRelative = Camera->GetRelativeTransform();

        Camera->DetachFromComponent(
            FDetachmentTransformRules::KeepWorldTransform
        );

        const float Depth = FVector::DotProduct(
            Start.GetLocation() - Camera->GetComponentLocation(),
            Camera->GetForwardVector()
        );

        const float HalfWidth = FMath::Max(
            500.0f,
            Depth * FMath::Tan(
                FMath::DegreesToRadians(Camera->FieldOfView * 0.5f)
            )
        );

        Entrance =
            Start.GetLocation() -
            Camera->GetRightVector() * (HalfWidth + 200.0f);
    }
    else
    {
        Entrance =
            Start.GetLocation() -
            FVector(1200.0f, 0.0f, 0.0f);
    }


    if (!TitleWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "TitleFlow: TitleWidgetClass is not assigned. "
                "Set WBP_TitleScreen in BP_SpaceLightPawn > TitleFlow."
            )
        );

        RestoreGameplayStateIfTitleUnavailable();
        return;
    }

    Menu = CreateWidget<UCosmosTitleWidget>(
        PC,
        TitleWidgetClass
    );

    if (!Menu)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("TitleFlow: Failed to create the title widget.")
        );

        RestoreGameplayStateIfTitleUnavailable();
        return;
    }

    Menu->AddToViewport(100);

    Menu->OnNewGame.AddUObject(
        this,
        &UCosmosTitleFlow::NewGame
    );

    Menu->OnOptions.AddUObject(
        this,
        &UCosmosTitleFlow::OpenOptions
    );

    Menu->OnQuit.AddUObject(
        this,
        &UCosmosTitleFlow::Quit
    );

    Menu->OnVolume.AddUObject(
        this,
        &UCosmosTitleFlow::SetVolume
    );

    Menu->OnSensitivity.AddUObject(
        this,
        &UCosmosTitleFlow::SetSensitivity
    );

    Menu->ConfigureSettings(
        Preferences->Volume,
        Preferences->Sensitivity
    );

    PC->bShowMouseCursor = true;

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(Menu->TakeWidget());
    PC->SetInputMode(InputMode);

    UpdateDogVisibility(false);
}

void UCosmosTitleFlow::RestoreGameplayStateIfTitleUnavailable()
{
    Phase = ECosmosOpeningPhase::Playing;
    GetOwner()->SetActorEnableCollision(bOriginalCollision);

    APawn* PawnOwner = Cast<APawn>(GetOwner());
    APlayerController* PC = PawnOwner
        ? Cast<APlayerController>(PawnOwner->GetController())
        : nullptr;

    if (PC)
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }

    UpdateDogVisibility(true);
}

void UCosmosTitleFlow::UpdateDogVisibility(bool bVisible)
{
    TArray<USceneComponent*> Components;
    GetOwner()->GetComponents(Components);

    for (USceneComponent* Component : Components)
    {
        if (!Component)
        {
            continue;
        }

        const FName Name = Component->GetFName();

        if (Name == TEXT("DogMesh") ||
            Name == TEXT("AnimatedPlayerMesh") ||
            Name == TEXT("SpaceHelmet") ||
            Name == TEXT("PlayerFillLight"))
        {
            Component->SetVisibility(bVisible, true);
        }

        if (Name == TEXT("BeamMesh") ||
            Name == TEXT("SpotLight"))
        {
            const bool bLightVisible =
                bVisible &&
                (
                    Phase == ECosmosOpeningPhase::Tutorial ||
                    Phase == ECosmosOpeningPhase::Playing
                );

            Component->SetVisibility(bLightVisible, true);
        }
    }
}

void UCosmosTitleFlow::NewGame()
{
    if (auto* Loading = GetWorld()->GetGameInstance()->GetSubsystem<ULGLoadingScreenSubsystem>())
        if (Loading->IsLoading()) return;
    if (Phase != ECosmosOpeningPhase::Title)
    {
        return;
    }

    Phase = ECosmosOpeningPhase::Entering;
    EntranceTime = 0.0f;

    GetOwner()->SetActorLocation(
        Entrance,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    UpdateDogVisibility(true);

    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
    {
        if (APlayerController* PC =
            Cast<APlayerController>(PawnOwner->GetController()))
        {
            PC->bShowMouseCursor = false;
            PC->SetInputMode(FInputModeGameOnly());
        }
    }
}

void UCosmosTitleFlow::OpenOptions()
{
    if (!Menu || !Preferences)
    {
        return;
    }

    Menu->ConfigureSettings(
        Preferences->Volume,
        Preferences->Sensitivity
    );
}

void UCosmosTitleFlow::Quit()
{
    SavePreferences();

    APawn* PawnOwner = Cast<APawn>(GetOwner());

    UKismetSystemLibrary::QuitGame(
        this,
        PawnOwner
            ? Cast<APlayerController>(PawnOwner->GetController())
            : nullptr,
        EQuitPreference::Quit,
        false
    );
}

void UCosmosTitleFlow::SetVolume(float Value)
{
    if (!Preferences)
    {
        Preferences = NewObject<UCosmosPreferences>(this);
    }

    Preferences->Volume = FMath::Clamp(Value, 0.0f, 1.0f);

    if (GetWorld())
    {
        if (FAudioDeviceHandle Audio =
            GetWorld()->GetAudioDevice())
        {
            Audio->SetTransientPrimaryVolume(
                Preferences->Volume
            );
        }
    }

    SavePreferences();
}

void UCosmosTitleFlow::SetSensitivity(float Value)
{
    const bool bHadPreferences = Preferences != nullptr;

    if (!Preferences)
    {
        return;
    }

    Preferences->Sensitivity =
        FMath::Clamp(
            FMath::RoundToFloat(Value * 10.0f) / 10.0f,
            0.5f,
            1.5f
        );

    SavePreferences();
}

void UCosmosTitleFlow::SavePreferences()
{
    const bool bHadPreferences = Preferences != nullptr;

    if (!Preferences)
    {
        return;
    }

    UGameplayStatics::SaveGameToSlot(
        Preferences,
        TEXT("CosmosPreferences"),
        0
    );
}

bool UCosmosTitleFlow::HandleStartInput()
{
    if (!IsBlockingMovement())
    {
        return false;
    }

    if (Phase != ECosmosOpeningPhase::Tutorial)
    {
        return true;
    }

    Phase = ECosmosOpeningPhase::Playing;

    if (Camera && CameraParent)
    {
        Camera->AttachToComponent(
            CameraParent,
            FAttachmentTransformRules::KeepWorldTransform,
            CameraSocket
        );

        Camera->SetRelativeTransform(CameraRelative);
    }

    GetOwner()->SetActorEnableCollision(bOriginalCollision);

    if (Menu)
    {
        Menu->RemoveFromParent();
    }

    return false;
}

void UCosmosTitleFlow::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    if (!bInitialized)
    {
        InitializeOpening();
    }

    if (!IsBlockingMovement())
    {
        return;
    }

    if (Phase == ECosmosOpeningPhase::Entering)
    {
        EntranceTime += DeltaTime;

        const float Alpha = FMath::Clamp(
            EntranceTime / FMath::Max(0.1f, EntranceDuration),
            0.0f,
            1.0f
        );

        const float Smooth =
            FMath::SmoothStep(0.0f, 1.0f, Alpha);

        GetOwner()->SetActorLocation(
            FMath::Lerp(
                Entrance,
                Start.GetLocation(),
                Smooth
            ),
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );

        if (Alpha >= 1.0f)
        {
            GetOwner()->SetActorTransform(Start);

            Phase = ECosmosOpeningPhase::Tutorial;
            UpdateDogVisibility(true);

            if (Menu)
            {
                Menu->ShowTutorial(true);
            }
        }
    }

}

void UCosmosTitleFlow::EndPlay(
    const EEndPlayReason::Type Reason)
{
    if (Menu)
    {
        Menu->RemoveFromParent();
    }

    if (PauseMenu)
    {
        PauseMenu->RemoveFromParent();
        PauseMenu = nullptr;
    }

    if (Preferences && GetWorld())
    {
        if (FAudioDeviceHandle Audio =
            GetWorld()->GetAudioDevice())
        {
            Audio->SetTransientPrimaryVolume(1.0f);
        }
    }

    Super::EndPlay(Reason);
}

void UCosmosTitleFlow::EnsurePreferences()
{
    if (Preferences) return;
    Preferences = Cast<UCosmosPreferences>(
        UGameplayStatics::LoadGameFromSlot(
            TEXT("CosmosPreferences"),
            0
        )
    );

    if (!Preferences) Preferences = NewObject<UCosmosPreferences>(this);
    if (GetWorld() && GetWorld()->WorldType == EWorldType::Game)
    {
        LGVideoSettings::Initialize(GetWorld());
        Preferences->bVideoSettingsInitialized = true;
        SavePreferences();
    }

    Preferences->Volume =
        FMath::RoundToFloat(FMath::Clamp(Preferences->Volume, 0.0f, 1.0f) * 10.0f) / 10.0f;

    Preferences->Sensitivity =
        FMath::Clamp(
            FMath::RoundToFloat(Preferences->Sensitivity * 10.0f) / 10.0f,
            0.5f,
            1.5f
        );

    SetVolume(Preferences->Volume);

}

void UCosmosTitleFlow::TogglePause()
{
    if (PauseMenu) { ResumeGame(); return; }
    if (!bInitialized || IsBlockingMovement() || UGameplayStatics::IsGamePaused(this)) return;
    if (const auto* Dog = Cast<ASpaceLightPawn>(GetOwner()))
        if (Dog->IsEndingSequenceActive()) return;
    auto* Pawn = Cast<APawn>(GetOwner());
    auto* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
    if (!PC || !PC->IsLocalController() || !PauseWidgetClass) return;
    EnsurePreferences();
    PauseMenu = CreateWidget<UCosmosTitleWidget>(PC, PauseWidgetClass);
    if (!PauseMenu) return;
    PauseMenu->OnNewGame.AddUObject(this, &UCosmosTitleFlow::ResumeGame);
    PauseMenu->OnQuit.AddUObject(this, &UCosmosTitleFlow::PauseReturnToTitle);
    PauseMenu->OnVolume.AddUObject(this, &UCosmosTitleFlow::SetVolume);
    PauseMenu->OnSensitivity.AddUObject(this, &UCosmosTitleFlow::SetSensitivity);
    PauseMenu->AddToViewport(200);
    PauseMenu->ConfigureSettings(Preferences->Volume, Preferences->Sensitivity);
    if (!UGameplayStatics::SetGamePaused(this, true))
    {
        PauseMenu->RemoveFromParent(); PauseMenu = nullptr; return;
    }
    bMouseCursorBeforePause = PC->bShowMouseCursor;
    PC->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(PauseMenu->TakeWidget());
    PC->SetInputMode(Mode);
}

void UCosmosTitleFlow::ResumeGame()
{
    if (!PauseMenu) return;
    PauseMenu->RemoveFromParent();
    PauseMenu = nullptr;
    UGameplayStatics::SetGamePaused(this, false);
    if (auto* Pawn = Cast<APawn>(GetOwner()))
        if (auto* PC = Cast<APlayerController>(Pawn->GetController()))
        {
            PC->bShowMouseCursor = bMouseCursorBeforePause;
            PC->SetInputMode(FInputModeGameOnly());
            PC->FlushPressedKeys();
        }
}

void UCosmosTitleFlow::PauseReturnToTitle()
{
    if (PauseReturnToTitleLevel.IsNull()) return;
    SavePreferences();
    if (auto* Loading = GetWorld()->GetGameInstance()->GetSubsystem<ULGLoadingScreenSubsystem>())
        Loading->BeginLoading();
    if (auto* Dog = Cast<ASpaceLightPawn>(GetOwner())) Dog->BeginLevelTransition();
    ResumeGame();
    UGameplayStatics::OpenLevelBySoftObjectPtr(this, PauseReturnToTitleLevel);
}


bool UCosmosTitleFlow::IsOpeningReadyForDisplay() const
{
    return !EnableTitleScreen || (bInitialized && Camera && Menu && Menu->IsInViewport());
}
