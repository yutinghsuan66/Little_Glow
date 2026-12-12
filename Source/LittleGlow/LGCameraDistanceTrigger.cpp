#include "LGCameraDistanceTrigger.h"
#include "LGSpaceLightPawn.h"
#include "LGDoubleSlidingDoorTrigger.h"
#include "EngineUtils.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

ALGCameraDistanceTrigger::ALGCameraDistanceTrigger()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;

    TriggerBox->SetBoxExtent(FVector(100.0f, 500.0f, 500.0f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
}

void ALGCameraDistanceTrigger::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGCameraDistanceTrigger::HandleBeginOverlap
    );

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (PlayerPawn && TriggerBox->IsOverlappingActor(PlayerPawn))
    {
        ApplyToPawn(Cast<ASpaceLightPawn>(PlayerPawn), false, true);
    }
}

void ALGCameraDistanceTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);

    if (!PlayerPawn || OtherActor != PlayerPawn || OtherComponent != PlayerPawn->GetRootComponent())
    {
        return;
    }

    ASpaceLightPawn* Pawn = Cast<ASpaceLightPawn>(PlayerPawn);
    if (!Pawn || Pawn->IsDogMovementFrozen()) return;
    ApplyToPawn(Pawn, false, true);
}

void ALGCameraDistanceTrigger::StartCameraBlend(AActor* PlayerActor, bool bImmediate)
{
    if (!PlayerActor)
    {
        return;
    }

    USpringArmComponent* SpringArm =
        PlayerActor->FindComponentByClass<USpringArmComponent>();

    if (!SpringArm)
    {
        return;
    }

    ActiveSpringArm = SpringArm;
    BlendStartDistance = SpringArm->TargetArmLength;
    BlendElapsed = 0.0f;

    ActiveCamera = nullptr;
    CameraOffsetPerDistance = FVector::ZeroVector;
    UCameraComponent* Camera = PlayerActor->FindComponentByClass<UCameraComponent>();
    if (bKeepPlayerScreenPosition && Camera && Camera->GetAttachParent() == SpringArm)
    {
        ActiveCamera = Camera;
        BlendStartCameraLocation = Camera->GetRelativeLocation();
        const FVector CameraForward = Camera->GetForwardVector();
        const FVector CameraFromPlayer = Camera->GetComponentLocation()
            - PlayerActor->GetActorLocation();
        const float ViewDepth = -FVector::DotProduct(CameraFromPlayer, CameraForward);
        if (ViewDepth > KINDA_SMALL_NUMBER)
        {
            const FVector ScreenOffset = CameraFromPlayer
                - CameraForward * FVector::DotProduct(CameraFromPlayer, CameraForward);
            const float DepthPerDistance = FVector::DotProduct(
                SpringArm->GetTargetRotation().Vector(), CameraForward);
            CameraOffsetPerDistance = SpringArm->GetSocketTransform(
                Camera->GetAttachSocketName()).InverseTransformVector(
                    ScreenOffset * (DepthPerDistance / ViewDepth));
        }
    }

    const float SafeTargetDistance = FMath::Max(0.0f, TargetCameraDistance);
    const float SafeBlendTime = FMath::Max(0.0f, BlendTime);

    if (bImmediate || SafeBlendTime <= KINDA_SMALL_NUMBER)
    {
        ApplyCameraDistance(SafeTargetDistance);
        bBlending = false;
        SetActorTickEnabled(false);
        return;
    }

    bBlending = true;
    SetActorTickEnabled(true);
}

void ALGCameraDistanceTrigger::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bBlending || !ActiveSpringArm.IsValid())
    {
        bBlending = false;
        SetActorTickEnabled(false);
        return;
    }

    const float SafeBlendTime = FMath::Max(BlendTime, KINDA_SMALL_NUMBER);
    const float SafeTargetDistance = FMath::Max(0.0f, TargetCameraDistance);

    BlendElapsed += DeltaTime;

    const float Alpha = FMath::Clamp(
        BlendElapsed / SafeBlendTime,
        0.0f,
        1.0f
    );

    const float SmoothedAlpha = FMath::InterpEaseInOut(
        0.0f,
        1.0f,
        Alpha,
        2.0f
    );

    ApplyCameraDistance(FMath::Lerp(
        BlendStartDistance,
        SafeTargetDistance,
        SmoothedAlpha
    ));

    if (Alpha >= 1.0f)
    {
        ApplyCameraDistance(SafeTargetDistance);
        bBlending = false;
        SetActorTickEnabled(false);
    }
}

void ALGCameraDistanceTrigger::ApplyCameraDistance(float Distance)
{
    if (USpringArmComponent* SpringArm = ActiveSpringArm.Get())
    {
        SpringArm->TargetArmLength = Distance;
        if (UCameraComponent* Camera = ActiveCamera.Get())
        {
            if (Camera->GetAttachParent() == SpringArm)
            {
                Camera->SetRelativeLocation(BlendStartCameraLocation
                    + CameraOffsetPerDistance * (Distance - BlendStartDistance));
            }
        }
    }
}

void ALGCameraDistanceTrigger::CancelCameraBlend()
{
    bBlending = false;
    SetActorTickEnabled(false);
}

void ALGCameraDistanceTrigger::ApplyToPawn(ASpaceLightPawn* Pawn, bool bImmediate, bool bRecordCheckpoint)
{
    if (!Pawn) return;
    if (bUseAsCheckpoint) Pawn->SetAreaBackgroundSound(AreaBackgroundSound);
    
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
    {
        if (It->ActiveSpringArm.IsValid() && It->ActiveSpringArm->GetOwner() == Pawn)
            It->CancelCameraBlend();
    }
    StartCameraBlend(Pawn, bImmediate);
    if (bImmediate && IsValid(DoorToOpenOnStart))
        DoorToOpenOnStart->OpenDoorImmediately();
    if (bRecordCheckpoint && bUseAsCheckpoint && ActiveSpringArm.IsValid())
    {
        const float Distance = FMath::Max(0.f, TargetCameraDistance);
        UCameraComponent* Camera = Pawn->FindComponentByClass<UCameraComponent>();
        const FVector FinalLocation = ActiveCamera.IsValid()
            ? BlendStartCameraLocation + CameraOffsetPerDistance * (Distance - BlendStartDistance)
            : (Camera ? Camera->GetRelativeLocation() : FVector::ZeroVector);
        FTransform Spawn = Pawn->GetActorTransform();
        Spawn.SetLocation(GetActorLocation());
        Pawn->SetCameraCheckpoint(this, Spawn, Distance, FinalLocation);
    }
}
