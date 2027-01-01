#include "LGSpaceLightPawn.h"

#include "LGTitleFlow.h"
#include "LGBeamOcclusionComponent.h"
#include "LGEnvironmentManager.h"
#include "LGDoubleSlidingDoorTrigger.h"
#include "LGLightOrb.h"
#include "LGMovingAnimatedObstacle.h"
#include "LGMovingObstacleTrigger.h"
#include "LGChasingAnimatedObstacle.h"
#include "LGChasingObstacleTrigger.h"
#include "LGAutoDescendTrigger.h"
#include "LGCameraDistanceTrigger.h"
#include "LGWaterContactTrigger.h"

#include "Engine/GameViewportClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialParameterCollection.h"

void ASpaceLightPawn::SetCheckpointTransform(
    const FTransform& NewCheckpointTransform)
{
    CheckpointTransform = NewCheckpointTransform;
    CheckpointCameraTrigger.Reset();
    if (CameraBoom) CheckpointCameraDistance = CameraBoom->TargetArmLength;
    if (Camera) CheckpointCameraLocation = Camera->GetRelativeLocation();
    CheckpointForwardSpeed = ForwardSpeed;
    if (DogMesh)
    {
        CheckpointDogRotation = DogMesh->GetRelativeRotation();
    }

    if (ALGEnvironmentManager* EnvironmentManager =
        (CheckpointEnvironmentManager.IsValid()
            ? CheckpointEnvironmentManager.Get()
            : Cast<ALGEnvironmentManager>(UGameplayStatics::GetActorOfClass(
                this, ALGEnvironmentManager::StaticClass()))))
    {
        const FName ActiveEnvironment =
            EnvironmentManager->GetActiveEnvironment();

        if (!ActiveEnvironment.IsNone())
        {
            CheckpointEnvironment = ActiveEnvironment;
        }
    }
}

void ASpaceLightPawn::HandleCollision(
    UPrimitiveComponent* HitComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    FVector NormalImpulse,
    const FHitResult& Hit)
{
    if (TitleFlow && TitleFlow->IsBlockingMovement())
    {
        return;
    }

    if (!OtherActor ||
        OtherActor == this ||
        OtherComp == BeamMesh ||
        bFailureInProgress)
    {
        return;
    }

    if (bWaterContactAllowed && IsWaterSurfaceActor(OtherActor))
    {
        IgnoreWaterActorForMovement(OtherActor);
        return;
    }

    TriggerFailure();
}

void ASpaceLightPawn::TriggerFailure()
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bFailureInProgress || bWaitingForRespawnInput)
    {
        return;
    }

    bFailureInProgress = true;
    RestoreAutoDescentLight();
    bAutoDescending = false;
    bWaitingAfterAutoDescent = false;
    VerticalVelocity = 0.0f;

    FailureTime = 0.f;
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        FailureViewport = Viewport;
        FailureCover = SNew(SBorder)
            .Visibility(EVisibility::HitTestInvisible)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor::Black);
        FailureCover->SetRenderOpacity(0.f);
        Viewport->AddViewportWidgetContent(FailureCover.ToSharedRef(), MAX_int32 - 2);
    }
}

void ASpaceLightPawn::RemoveFailureCover()
{
    if (FailureViewport.IsValid() && FailureCover)
        FailureViewport->RemoveViewportWidgetContent(FailureCover.ToSharedRef());
    FailureCover.Reset();
    FailureViewport.Reset();
}

void ASpaceLightPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveFailureCover();
    Super::EndPlay(Reason);
}

void ASpaceLightPawn::UpdateFailureFade(float DeltaTime)
{
    constexpr float FadeOut = 0.35f;
    constexpr float Hold = 0.16f;
    constexpr float FadeIn = 0.55f;
    FailureTime += FMath::Min(DeltaTime, 0.05f);
    if (!bWaitingForRespawnInput)
    {
        const float T = FMath::Min(FailureTime / FadeOut, 1.f);
        if (FailureCover) FailureCover->SetRenderOpacity(FMath::SmoothStep(0.f, 1.f, T));
        if (T >= 1.f)
        {
            FailureTime = 0.f;
            ResetAtCheckpoint();
        }
        return;
    }

    const float T = FMath::Clamp((FailureTime - Hold) / FadeIn, 0.f, 1.f);
    if (FailureCover) FailureCover->SetRenderOpacity(1.f - FMath::SmoothStep(0.f, 1.f, T));
    if (T >= 1.f)
    {
        RemoveFailureCover();
        bFailureInProgress = false;
    }
}

void ASpaceLightPawn::ResetAtCheckpoint()
{
    SetActorTransform(
        CheckpointTransform,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (DogMesh)
    {
        DogMesh->SetRelativeRotation(CheckpointDogRotation);
    }
    ForwardSpeed = CheckpointForwardSpeed;
    UpdateLightDirection();
    VerticalVelocity = 0.0f;
    bIsPressingDown = false;
    bWaterContactAllowed = false;
    ClearWaterMovementIgnores();

    CurrentLightEnergy = FMath::Max(1.0f, MaxLightEnergy);
    UpdateLightFromEnergy();

    for (TActorIterator<ALGLightOrb> It(GetWorld()); It; ++It)
    {
        It->ResetOrb();
    }

    for (TActorIterator<ALGDoubleSlidingDoorTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetDoor();
    }

    for (TActorIterator<ALGMovingAnimatedObstacle> It(GetWorld());
         It;
         ++It)
    {
        It->ResetObstacle();
    }

    for (TActorIterator<ALGMovingObstacleTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetTrigger();
    }

    for (TActorIterator<ALGChasingAnimatedObstacle> It(GetWorld());
         It;
         ++It)
    {
        It->ResetObstacle();
    }

    for (TActorIterator<ALGChasingObstacleTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetTrigger();
    }

    for (TActorIterator<ALGAutoDescendTrigger> It(GetWorld()); It; ++It)
    {
        It->ResetAfterRespawn();
    }

    if (ALGEnvironmentManager* EnvironmentManager =
        (CheckpointEnvironmentManager.IsValid()
            ? CheckpointEnvironmentManager.Get()
            : Cast<ALGEnvironmentManager>(UGameplayStatics::GetActorOfClass(
                this, ALGEnvironmentManager::StaticClass()))))
    {
        if (!CheckpointEnvironment.IsNone())
        {
            EnvironmentManager->SetActiveEnvironment(
                CheckpointEnvironment
            );
        }
        else
        {
            EnvironmentManager->ResetToInitialEnvironment();
        }
    }

    RestoreCheckpointCamera();
    bWaitingForRespawnInput = true;

    for (TActorIterator<ALGWaterContactTrigger> It(GetWorld()); It; ++It)
    {
        It->RefreshForPawn(this);
    }
}

void ASpaceLightPawn::SetCameraCheckpoint(ALGCameraDistanceTrigger* Trigger,
    const FTransform& Spawn, float CameraDistance, const FVector& CameraLocation)
{
    SetCheckpointTransform(Spawn);
    CheckpointCameraTrigger = Trigger;
    CheckpointCameraDistance = CameraDistance;
    CheckpointCameraLocation = CameraLocation;
}

void ASpaceLightPawn::RestoreCheckpointCamera()
{
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
    if (CameraBoom) CameraBoom->TargetArmLength = CheckpointCameraDistance;
    if (Camera) Camera->SetRelativeLocation(CheckpointCameraLocation);
    if (ALGCameraDistanceTrigger* Trigger = CheckpointCameraTrigger.Get())
        Trigger->ApplyToPawn(this, true, false);
}


void ASpaceLightPawn::BeginLevelTransition()
{
    bLevelTransitionActive = true;
    bIsPressingDown = false;
    VerticalVelocity = 0.f;
    SetActorEnableCollision(false);
    HideLightForEnding();
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
}

void ASpaceLightPawn::HideLightForEnding()
{
    if (SpotLight) SpotLight->SetVisibility(false);
    if (BeamMesh) BeamMesh->SetVisibility(false);

    if (FlashlightRevealParameters)
    {
        UKismetMaterialLibrary::SetScalarParameterValue(
            this, FlashlightRevealParameters, TEXT("RevealEnabled"), 0.0f);
    }
}

bool ASpaceLightPawn::BeginEndingSequence()
{
    if (bEndingSequenceActive || bFailureInProgress || bAutoDescending ||
        (TitleFlow && TitleFlow->IsBlockingMovement())) return false;
    bEndingSequenceActive = true;
    bWaitingAfterAutoDescent = false;
    bWaitingForRespawnInput = false;
    bIsPressingDown = false;
    VerticalVelocity = 0.0f;
    SetActorEnableCollision(false);
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
    return true;
}
