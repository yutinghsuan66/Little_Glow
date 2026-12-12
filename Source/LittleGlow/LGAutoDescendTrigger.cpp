#include "LGAutoDescendTrigger.h"

#include "LGSpaceLightPawn.h"
#include "Components/BoxComponent.h"
#include "Engine/TargetPoint.h"

ALGAutoDescendTrigger::ALGAutoDescendTrigger()
{
    PrimaryActorTick.bCanEverTick = false;
    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetBoxExtent(FVector(100.0f, 250.0f, 250.0f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this, &ALGAutoDescendTrigger::HandleBeginOverlap);
}

void ALGAutoDescendTrigger::ResetTrigger()
{
    bTriggered = false;
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ALGAutoDescendTrigger::ResetAfterRespawn()
{
    if (bResetOnRespawn)
    {
        ResetTrigger();
    }
}

void ALGAutoDescendTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (bTriggerOnlyOnce && bTriggered)
    {
        return;
    }
    ASpaceLightPawn* Pawn = Cast<ASpaceLightPawn>(OtherActor);
    if (!Pawn || OtherComponent != Pawn->GetRootComponent())
    {
        return;
    }
    const bool bStarted = DescentTarget
        ? Pawn->BeginAutoDescentToLocation(DescentTarget->GetActorLocation(),
            DescentDuration, bStopAtDestination, bHideLightDuringDescent)
        : Pawn->BeginAutoDescent(DescentDistance, DescentDuration,
            bStopAtDestination, bHideLightDuringDescent);
    if (!bStarted)
    {
        return;
    }
    const int32 Direction = DirectionAfterDescent == ELGDescentTravelDirection::Left ? -1
        : DirectionAfterDescent == ELGDescentTravelDirection::Right ? 1 : 0;
    Pawn->SetAutoDescentDogRotation(DogRotationOffset, Direction);
    bTriggered = true;
    if (bTriggerOnlyOnce)
    {
        TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}
