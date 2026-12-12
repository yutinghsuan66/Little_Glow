#include "LGChasingAnimatedObstacle.h"

#include "LGSpaceLightPawn.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ALGChasingAnimatedObstacle::ALGChasingAnimatedObstacle()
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
        &ALGChasingAnimatedObstacle::HandleHitBoxBeginOverlap
    );
}

void ALGChasingAnimatedObstacle::BeginPlay()
{
    Super::BeginPlay();

    HitBox->SetBoxExtent(HitBoxExtent);
    StartLocation = GetActorLocation();

    SetActorTickEnabled(false);

    if (bHiddenUntilActivated)
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
    }
}

void ALGChasingAnimatedObstacle::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    if (HitBox)
    {
        HitBox->SetBoxExtent(HitBoxExtent);
    }
}

void ALGChasingAnimatedObstacle::ActivateObstacle()
{
    if (bActivated)
    {
        return;
    }

    bActivated = true;
    bChasing = false;

    TargetPlayer = Cast<ASpaceLightPawn>(
        UGameplayStatics::GetPlayerPawn(this, 0)
    );

    SetActorLocation(
        StartLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (StartDelay > KINDA_SMALL_NUMBER)
    {
        GetWorldTimerManager().SetTimer(
            StartDelayTimer,
            this,
            &ALGChasingAnimatedObstacle::BeginChase,
            StartDelay,
            false
        );
        return;
    }

    BeginChase();
}

void ALGChasingAnimatedObstacle::BeginChase()
{
    if (!bActivated)
    {
        return;
    }

    if (!TargetPlayer)
    {
        TargetPlayer = Cast<ASpaceLightPawn>(
            UGameplayStatics::GetPlayerPawn(this, 0)
        );
    }

    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);

    if (Animation)
    {
        SkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        SkeletalMesh->PlayAnimation(Animation, true);
    }

    bChasing = true;
    SetActorTickEnabled(true);
}

void ALGChasingAnimatedObstacle::ResetObstacle()
{
    GetWorldTimerManager().ClearTimer(StartDelayTimer);

    bActivated = false;
    bChasing = false;
    TargetPlayer = nullptr;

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
}

void ALGChasingAnimatedObstacle::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bActivated || !bChasing || !TargetPlayer)
    {
        return;
    }

    const FVector CurrentLocation = GetActorLocation();
    const FVector PlayerLocation = TargetPlayer->GetActorLocation();

    FVector DesiredLocation = CurrentLocation;

    if (bFollowPlayerX)
    {
        DesiredLocation.X = PlayerLocation.X;
    }

    if (bFollowPlayerZ)
    {
        DesiredLocation.Z = PlayerLocation.Z;
    }

    DesiredLocation.Y = StartLocation.Y;

    const FVector NewLocation = FMath::VInterpConstantTo(
        CurrentLocation,
        DesiredLocation,
        DeltaTime,
        FMath::Max(0.0f, ChaseSpeed)
    );

    SetActorLocation(
        NewLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );
}

void ALGChasingAnimatedObstacle::HandleHitBoxBeginOverlap(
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
