#include "LGSpaceLightPawn.h"

#include "LGTitleFlow.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"

bool ASpaceLightPawn::BeginAutoDescent(float Distance, float Duration,
    bool bStopAtDestination, bool bHideLightDuringDescent)
{
    if (!FMath::IsFinite(Distance) || Distance <= 0.0f)
    {
        return false;
    }
    return BeginAutoDescentToLocation(
        GetActorLocation() - FVector(0.0f, 0.0f, Distance), Duration,
        bStopAtDestination, bHideLightDuringDescent);
}

bool ASpaceLightPawn::BeginAutoDescentToLocation(
    const FVector& Destination, float Duration,
    bool bStopAtDestination, bool bHideLightDuringDescent)
{
    if (bAutoDescending || IsDogMovementFrozen() ||
        (TitleFlow && TitleFlow->IsBlockingMovement()) ||
        Destination.ContainsNaN() || !FMath::IsFinite(Duration) ||
        Destination.Z >= GetActorLocation().Z || Duration <= 0.0f)
    {
        return false;
    }
    AutoDescentStart = GetActorLocation();
    AutoDescentEnd = Destination;
    AutoDescentDuration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
    AutoDescentElapsed = 0.0f;
    bRotateDogDuringDescent = false;
    AutoDescentTravelDirection = 0;
    bAutoDescending = true;
    bAutoDescentStopAtDestination = bStopAtDestination;
    bAutoDescentLightHidden = bHideLightDuringDescent;
    if (bAutoDescentLightHidden)
    {
        bAutoDescentSpotWasVisible = SpotLight && SpotLight->IsVisible();
        bAutoDescentBeamWasVisible = BeamMesh && BeamMesh->IsVisible();
        if (SpotLight) SpotLight->SetVisibility(false);
        if (BeamMesh) BeamMesh->SetVisibility(false);
    }
    VerticalVelocity = 0.0f;
    SecondsSincePlayerInput = 0.0f;
    return true;
}

void ASpaceLightPawn::SetAutoDescentDogRotation(FRotator RotationOffset, int32 TravelDirection)
{
    if (!bAutoDescending || !DogMesh || RotationOffset.ContainsNaN())
    {
        return;
    }

    AutoDescentTravelDirection = FMath::Clamp(TravelDirection, -1, 1);

    FRotator TargetOffset = RotationOffset;
    const int32 TargetDirection = AutoDescentTravelDirection != 0
        ? AutoDescentTravelDirection
        : (ForwardSpeed < 0.0f ? -1 : 1);
    if (TargetDirection != InitialDogTravelDirection)
    {
        TargetOffset.Yaw += 180.0f;
    }

    AutoDescentDogStart = DogMesh->GetRelativeRotation().Quaternion();
    AutoDescentDogEnd = TargetOffset.Quaternion() * InitialDogRotation;
    bRotateDogDuringDescent = !AutoDescentDogStart.Equals(AutoDescentDogEnd, KINDA_SMALL_NUMBER);
}

void ASpaceLightPawn::UpdateAutoDescent(float DeltaTime)
{
    AutoDescentElapsed = FMath::Min(
        AutoDescentElapsed + DeltaTime, AutoDescentDuration);
    const float Alpha = AutoDescentElapsed / AutoDescentDuration;
    const float SmoothAlpha = Alpha * Alpha * (3.0f - 2.0f * Alpha);
    const FVector NextLocation = FMath::Lerp(
        AutoDescentStart, AutoDescentEnd, SmoothAlpha);

    FHitResult Hit;
    MoveWithWaterContact(NextLocation, Hit);

    if (!bAutoDescending || bFailureInProgress)
    {
        return;
    }
    if (Hit.bBlockingHit)
    {
        if (!(bWaterContactAllowed && IsWaterSurfaceActor(Hit.GetActor())))
        {
            TriggerFailure();
        }
        return;
    }
    if (bRotateDogDuringDescent && DogMesh)
    {
        DogMesh->SetRelativeRotation(FQuat::Slerp(
            AutoDescentDogStart, AutoDescentDogEnd, SmoothAlpha));
    }
    if (Alpha >= 1.0f)
    {
        FinishAutoDescent();
    }
}

void ASpaceLightPawn::FinishAutoDescent()
{
    if (AutoDescentTravelDirection != 0)
    {
        ForwardSpeed = FMath::Abs(ForwardSpeed) * AutoDescentTravelDirection;
        UpdateLightDirection();
    }
    bAutoDescending = false;
    bWaitingAfterAutoDescent = bAutoDescentStopAtDestination;
    if (bWaitingAfterAutoDescent) bIsPressingDown = false;
    VerticalVelocity = 0.0f;
    SecondsSincePlayerInput = 0.0f;
    RestoreAutoDescentLight();
}

void ASpaceLightPawn::RestoreAutoDescentLight()
{
    if (!bAutoDescentLightHidden)
    {
        return;
    }
    if (SpotLight) SpotLight->SetVisibility(bAutoDescentSpotWasVisible);
    if (BeamMesh) BeamMesh->SetVisibility(bAutoDescentBeamWasVisible);
    bAutoDescentLightHidden = false;
}

void ASpaceLightPawn::StartPressDown()
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bWaitingForLevelStartInput)
    {
        if (!bLevelStartInputArmed || GetWorld()->GetTimeSeconds() < LevelStartInputReadyTime) return;
        bWaitingForLevelStartInput = false;
        VerticalVelocity = 0.f;
    }
    if (bAutoDescending)
    {
        bIsPressingDown = true;
        return;
    }

    SecondsSincePlayerInput = 0.0f;

    if (TitleFlow && TitleFlow->HandleStartInput())
    {
        return;
    }

    if (bFailureInProgress)
    {
        return;
    }

    bWaitingForRespawnInput = false;
    bWaitingAfterAutoDescent = false;
    bIsPressingDown = true;
}

void ASpaceLightPawn::StopPressDown()
{

    bIsPressingDown = false;

    if (VerticalVelocity < 0.0f)
    {
        VerticalVelocity = 0.0f;
    }
}

void ASpaceLightPawn::SweepLight(const FInputActionValue& Value)
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bAutoDescending || bWaitingAfterAutoDescent)
    {
        return;
    }

    if (TitleFlow && TitleFlow->IsBlockingLight())
    {
        return;
    }

    const float MouseY =
        Value.Get<float>() *
        (TitleFlow ? TitleFlow->GetSensitivity() : 1.0f);

    if (!FMath::IsNearlyZero(MouseY))
    {
        SecondsSincePlayerInput = 0.0f;
    }

    CurrentLightPitch += MouseY * LightSweepSpeed;

    CurrentLightPitch = FMath::Clamp(
        CurrentLightPitch,
        MinLightPitch,
        MaxLightPitch
    );

    if (SpotLight)
    {
        UpdateLightDirection();
    }
}

void ASpaceLightPawn::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ASpaceLightPawn::PausePressed);

    UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!EnhancedInputComponent)
    {
        return;
    }

    if (PressDownAction)
    {
        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Started,
            this,
            &ASpaceLightPawn::StartPressDown
        );

        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Completed,
            this,
            &ASpaceLightPawn::StopPressDown
        );

        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Canceled,
            this,
            &ASpaceLightPawn::StopPressDown
        );
    }

    if (SweepLightAction)
    {
        EnhancedInputComponent->BindAction(
            SweepLightAction,
            ETriggerEvent::Triggered,
            this,
            &ASpaceLightPawn::SweepLight
        );
    }
}



bool ASpaceLightPawn::IsWaterSurfaceActor(const AActor* Actor) const
{
    if (!IsValid(Actor) || Actor == this) return false;
    if (Actor->ActorHasTag(TEXT("WaterSurface"))) return true;
    for (const TWeakObjectPtr<AActor>& WaterActor : RegisteredWaterSurfaces)
    {
        if (WaterActor.Get() == Actor) return true;
    }

    for (const UClass* Class = Actor->GetClass(); Class; Class = Class->GetSuperClass())
    {
        if (Class->GetPathName() == TEXT("/Script/Water.WaterBody")) return true;
    }
    return false;
}

void ASpaceLightPawn::RegisterWaterSurfaceActor(AActor* WaterActor)
{
    if (!IsValid(WaterActor) || WaterActor == this) return;
    RegisteredWaterSurfaces.AddUnique(WaterActor);
    if (bWaterContactAllowed) IgnoreWaterActorForMovement(WaterActor);
}

void ASpaceLightPawn::IgnoreWaterActorForMovement(AActor* Actor)
{
    if (!Capsule || !IsValid(Actor) || Capsule->GetMoveIgnoreActors().Contains(Actor)) return;
    Capsule->IgnoreActorWhenMoving(Actor, true);
    WaterMovementIgnores.AddUnique(Actor);
}

void ASpaceLightPawn::ClearWaterMovementIgnores()
{
    if (Capsule)
    {
        for (const TWeakObjectPtr<AActor>& Actor : WaterMovementIgnores)
        {
            if (Actor.IsValid()) Capsule->IgnoreActorWhenMoving(Actor.Get(), false);
        }
    }
    WaterMovementIgnores.Reset();
}

bool ASpaceLightPawn::SetWaterContactAllowed(bool bAllowed)
{
    if (bFailureInProgress ||
        (TitleFlow && TitleFlow->IsBlockingMovement())) return false;
    bWaterContactAllowed = bAllowed;
    if (!bAllowed)
    {
        ClearWaterMovementIgnores();
        return true;
    }
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (IsWaterSurfaceActor(*It)) IgnoreWaterActorForMovement(*It);
    }
    return true;
}

void ASpaceLightPawn::MoveWithWaterContact(const FVector& Destination, FHitResult& OutHit)
{
    for (int32 Attempt = 0; Attempt < 8; ++Attempt)
    {
        OutHit = FHitResult();
        SetActorLocation(Destination, true, &OutHit);
        if (bFailureInProgress || !OutHit.bBlockingHit ||
            !bWaterContactAllowed || !IsWaterSurfaceActor(OutHit.GetActor())) return;
        IgnoreWaterActorForMovement(OutHit.GetActor());
    }
}

void ASpaceLightPawn::UpdateCameraHorizontalOffset(float DeltaTime)
{
    if (!CameraBoom)
    {
        return;
    }

    const float LeftwardOffset = (bAutoCameraHorizontalOffset && ForwardSpeed < 0.0f)
        ? 2.0f * FMath::Max(0.0f, CameraHorizontalOffset)
        : 0.0f;
    const float DesiredY = BaseCameraSocketOffsetY - LeftwardOffset;

    FVector Offset = CameraBoom->SocketOffset;
    if (DeltaTime <= 0.0f || CameraHorizontalFollowSpeed <= 0.0f)
    {
        Offset.Y = DesiredY;
    }
    else
    {
        Offset.Y = FMath::FInterpTo(
            Offset.Y, DesiredY, DeltaTime, CameraHorizontalFollowSpeed);
    }
    CameraBoom->SocketOffset = Offset;
}
