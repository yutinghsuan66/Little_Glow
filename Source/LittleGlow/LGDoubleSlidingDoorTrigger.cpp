#include "LGDoubleSlidingDoorTrigger.h"

#include "LGSpaceLightPawn.h"
#include "Kismet/GameplayStatics.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

ALGDoubleSlidingDoorTrigger::ALGDoubleSlidingDoorTrigger()
{
    PrimaryActorTick.bCanEverTick = true;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;

    TriggerBox->SetBoxExtent(FVector(100.0f, 200.0f, 200.0f));

    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);

    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGDoubleSlidingDoorTrigger::HandleTriggerBeginOverlap
    );
}

void ALGDoubleSlidingDoorTrigger::BeginPlay()
{
    Super::BeginPlay();

    if (LeftDoor)
    {
        SetDoorMovable(LeftDoor);

        LeftDoorStartLocation = LeftDoor->GetActorLocation();
        LeftDoorTargetLocation =
            LeftDoorStartLocation + LeftDoorMoveOffset;
    }

    if (RightDoor)
    {
        SetDoorMovable(RightDoor);

        RightDoorStartLocation = RightDoor->GetActorLocation();
        RightDoorTargetLocation =
            RightDoorStartLocation + RightDoorMoveOffset;
    }

    bDoorLocationsInitialized = true;
    if (bPendingImmediateOpen) OpenDoorImmediately();
}

void ALGDoubleSlidingDoorTrigger::OpenDoorImmediately()
{
    if (!bDoorLocationsInitialized)
    {
        bPendingImmediateOpen = true;
        return;
    }
    bPendingImmediateOpen = false;
    bOpening = false;
    bOpened = true;
    OpenElapsedTime = FMath::Max(OpenDuration, 0.0f);
    if (IsValid(LeftDoor))
        LeftDoor->SetActorLocation(LeftDoorTargetLocation, false, nullptr, ETeleportType::TeleportPhysics);
    if (IsValid(RightDoor))
        RightDoor->SetActorLocation(RightDoorTargetLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ALGDoubleSlidingDoorTrigger::ResetDoor()
{
    bPendingImmediateOpen = false;
    bOpening = false;
    bOpened = false;
    OpenElapsedTime = 0.0f;

    if (LeftDoor)
    {
        LeftDoor->SetActorLocation(
            LeftDoorStartLocation,
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );
    }

    if (RightDoor)
    {
        RightDoor->SetActorLocation(
            RightDoorStartLocation,
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );
    }
}

void ALGDoubleSlidingDoorTrigger::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bOpening || bOpened)
    {
        return;
    }

    OpenElapsedTime += DeltaTime;

    const float Alpha = FMath::Clamp(
        OpenElapsedTime / FMath::Max(OpenDuration, KINDA_SMALL_NUMBER),
        0.0f,
        1.0f
    );

    const float SmoothAlpha = FMath::InterpEaseInOut(
        0.0f,
        1.0f,
        Alpha,
        2.0f
    );

    if (LeftDoor)
    {
        LeftDoor->SetActorLocation(
            FMath::Lerp(
                LeftDoorStartLocation,
                LeftDoorTargetLocation,
                SmoothAlpha
            ),
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );
    }

    if (RightDoor)
    {
        RightDoor->SetActorLocation(
            FMath::Lerp(
                RightDoorStartLocation,
                RightDoorTargetLocation,
                SmoothAlpha
            ),
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );
    }

    if (Alpha >= 1.0f)
    {
        bOpening = false;
        bOpened = true;
    }
}

void ALGDoubleSlidingDoorTrigger::HandleTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if (bOpening || bOpened || !OtherActor)
    {
        return;
    }

    ASpaceLightPawn* SpacePawn = Cast<ASpaceLightPawn>(OtherActor);

    if (!SpacePawn)
    {
        return;
    }

    StartOpening();
}

void ALGDoubleSlidingDoorTrigger::StartOpening()
{
    if (bOpening || bOpened)
    {
        return;
    }

    OpenElapsedTime = 0.0f;
    bOpening = true;
    if (DoorOpenSound) UGameplayStatics::PlaySound2D(this, DoorOpenSound);
}

void ALGDoubleSlidingDoorTrigger::SetDoorMovable(AActor* DoorActor)
{
    if (!DoorActor)
    {
        return;
    }

    TArray<USceneComponent*> SceneComponents;
    DoorActor->GetComponents(SceneComponents);

    for (USceneComponent* SceneComponent : SceneComponents)
    {
        if (SceneComponent)
        {
            SceneComponent->SetMobility(EComponentMobility::Movable);
        }
    }
}
