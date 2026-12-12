#include "LGMovingAnimatedObstacle.h"

#include "LGSpaceLightPawn.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/TriggerBox.h"

ALGMovingAnimatedObstacle::ALGMovingAnimatedObstacle()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
    SkeletalMesh->SetupAttachment(SceneRoot);
    SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SkeletalMesh->SetGenerateOverlapEvents(false);
    SkeletalMesh->SetSimulatePhysics(false);
    SkeletalMesh->SetMobility(EComponentMobility::Movable);

    HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
    HitBox->SetupAttachment(SceneRoot);
    HitBox->SetBoxExtent(FVector(80.0f, 80.0f, 60.0f));
    HitBox->SetAbsolute(false, false, true);
    HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    HitBox->SetCollisionObjectType(ECC_WorldDynamic);
    HitBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    HitBox->SetGenerateOverlapEvents(true);

    HitBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGMovingAnimatedObstacle::HandleHitBoxBeginOverlap
    );

}

void ALGMovingAnimatedObstacle::SetLinkedActorHidden(bool bShouldHideLinkedActor)
{
    if (bHideLinkedActorUntilActivated && IsValid(LinkedActor) && LinkedActor != this)
    {
        LinkedActor->SetActorHiddenInGame(bShouldHideLinkedActor);
    }
}

void ALGMovingAnimatedObstacle::BeginPlay()
{
    Super::BeginPlay();

    HitBox->SetBoxExtent(HitBoxExtent);

    StartLocation = GetActorLocation();
    TargetLocation = StartLocation + MoveOffset;
    InitialMeshRotation = SkeletalMesh->GetRelativeRotation();
    InitialHorizontalDirection = GetInitialHorizontalDirection();

    if (MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer && IsValid(ChaseTrigger))
    {
        ChaseTrigger->OnActorBeginOverlap.AddUniqueDynamic(
            this, &ALGMovingAnimatedObstacle::HandleChaseTriggerOverlap);
    }

    if (MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer && IsValid(StopChaseTrigger))
    {
        StopChaseTrigger->OnActorBeginOverlap.AddUniqueDynamic(
            this, &ALGMovingAnimatedObstacle::HandleStopChaseTriggerOverlap);
    }

    SetActorTickEnabled(false);

    if (bHiddenUntilActivated)
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
    }

    SetLinkedActorHidden(bHiddenUntilActivated);

    if (bStartActivated)
    {
        ActivateObstacle();
    }
}

void ALGMovingAnimatedObstacle::ActivateObstacle()
{
    if (bActivated)
    {
        return;
    }

    bActivated = true;
    bMovingForward = true;
    MoveElapsedTime = 0.0f;
    SkeletalMesh->SetRelativeRotation(InitialMeshRotation);

    SetActorLocation(
        StartLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
    SetLinkedActorHidden(false);

    if (Animation)
    {
        SkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        SkeletalMesh->PlayAnimation(Animation, true);
    }

    SetActorTickEnabled(true);
}

void ALGMovingAnimatedObstacle::ResetObstacle()
{
    bActivated = false;
    bMovingForward = true;
    MoveElapsedTime = 0.0f;
    SkeletalMesh->SetRelativeRotation(InitialMeshRotation);

    SetActorTickEnabled(false);

    SetActorLocation(
        StartLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (bHiddenUntilActivated)
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
    }
    else
    {
        SetActorHiddenInGame(false);
        SetActorEnableCollision(true);
    }
    SetLinkedActorHidden(bHiddenUntilActivated);

    if (bStartActivated)
    {
        ActivateObstacle();
    }
}

void ALGMovingAnimatedObstacle::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bActivated)
    {
        return;
    }

    if (MovementMode == ELGAnimatedObstacleMovementMode::Original)
    {
        TickOriginalMovement(DeltaTime);
    }
    else if (MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer)
    {
        TickChaseMovement(DeltaTime);
    }
}

float ALGMovingAnimatedObstacle::GetInitialHorizontalDirection() const
{
    float DeltaX = 0.0f;

    if (MovementMode == ELGAnimatedObstacleMovementMode::Original)
    {
        DeltaX = MoveOffset.X;
    }
    else if (MovementMode == ELGAnimatedObstacleMovementMode::ChasePlayer)
    {
        DeltaX = 1.0f;
    }

    return FMath::IsNearlyZero(DeltaX) ? 0.0f : FMath::Sign(DeltaX);
}

void ALGMovingAnimatedObstacle::UpdateHorizontalFacing(const FVector& Direction)
{
    if (!bAutoFaceHorizontalMovement ||
        FMath::IsNearlyZero(Direction.X) ||
        FMath::IsNearlyZero(InitialHorizontalDirection))
    {
        return;
    }

    const bool bReversed = Direction.X * InitialHorizontalDirection < 0.0f;
    const FRotator NewRotation = InitialMeshRotation +
        FRotator(0.0f, bReversed ? 180.0f : 0.0f, 0.0f);
    SkeletalMesh->SetRelativeRotation(NewRotation);
}

void ALGMovingAnimatedObstacle::TickOriginalMovement(float DeltaTime)
{
    const float SafeDuration = FMath::Max(MoveDuration, KINDA_SMALL_NUMBER);

    MoveElapsedTime += DeltaTime;

    float Alpha = FMath::Clamp(
        MoveElapsedTime / SafeDuration,
        0.0f,
        1.0f
    );

    Alpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);

    const FVector FromLocation =
        bMovingForward ? StartLocation : TargetLocation;

    const FVector ToLocation =
        bMovingForward ? TargetLocation : StartLocation;

    UpdateHorizontalFacing(ToLocation - FromLocation);

    SetActorLocation(
        FMath::Lerp(FromLocation, ToLocation, Alpha),
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (MoveElapsedTime < SafeDuration)
    {
        return;
    }

    MoveElapsedTime = 0.0f;

    if (bPingPong)
    {
        bMovingForward = !bMovingForward;
    }
    else
    {
        SetActorTickEnabled(false);
    }
}

void ALGMovingAnimatedObstacle::TickChaseMovement(float DeltaTime)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!IsValid(PlayerPawn) || DeltaTime <= 0.0f)
    {
        return;
    }

    const FVector CurrentLocation = GetActorLocation();
    const FVector PlayerLocation = PlayerPawn->GetActorLocation();
    const FVector Target(PlayerLocation.X, StartLocation.Y, PlayerLocation.Z);
    const FVector Direction = Target - CurrentLocation;
    const float Distance = Direction.Size();

    if (Distance <= KINDA_SMALL_NUMBER ||
        (ChaseDetectionRange > 0.0f && Distance > ChaseDetectionRange))
    {
        return;
    }

    UpdateHorizontalFacing(Direction);

    const float Step = FMath::Min(FMath::Max(0.0f, ChaseSpeed) * DeltaTime, Distance);
    if (Step <= 0.0f)
    {
        return;
    }

    SetActorLocation(
        CurrentLocation + Direction / Distance * Step,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );
}

void ALGMovingAnimatedObstacle::HandleChaseTriggerOverlap(
    AActor* OverlappedActor, AActor* OtherActor)
{
    if (MovementMode != ELGAnimatedObstacleMovementMode::ChasePlayer ||
        OverlappedActor != ChaseTrigger ||
        !Cast<ASpaceLightPawn>(OtherActor))
    {
        return;
    }

    ActivateObstacle();
    if (ChaseStartSound) UGameplayStatics::PlaySound2D(this, ChaseStartSound);
}

void ALGMovingAnimatedObstacle::HandleStopChaseTriggerOverlap(
    AActor* OverlappedActor, AActor* OtherActor)
{
    if (MovementMode != ELGAnimatedObstacleMovementMode::ChasePlayer ||
        OverlappedActor != StopChaseTrigger ||
        !Cast<ASpaceLightPawn>(OtherActor) ||
        !bActivated)
    {
        return;
    }
    SetActorTickEnabled(false);
}

void ALGMovingAnimatedObstacle::HandleHitBoxBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    ASpaceLightPawn* SpacePawn = Cast<ASpaceLightPawn>(OtherActor);

    if (!SpacePawn)
    {
        return;
    }

    SpacePawn->TriggerFailure();
}
