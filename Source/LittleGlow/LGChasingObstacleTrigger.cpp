#include "LGChasingObstacleTrigger.h"

#include "LGChasingAnimatedObstacle.h"
#include "LGSpaceLightPawn.h"
#include "Kismet/GameplayStatics.h"

#include "Components/BoxComponent.h"

ALGChasingObstacleTrigger::ALGChasingObstacleTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(
        TEXT("TriggerBox")
    );
    RootComponent = TriggerBox;

    TriggerBox->SetBoxExtent(
        FVector(100.0f, 300.0f, 300.0f)
    );
    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );
    TriggerBox->SetCollisionObjectType(
        ECC_WorldDynamic
    );
    TriggerBox->SetCollisionResponseToAllChannels(
        ECR_Overlap
    );
    TriggerBox->SetGenerateOverlapEvents(true);

    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGChasingObstacleTrigger::HandleBeginOverlap
    );
}

void ALGChasingObstacleTrigger::ResetTrigger()
{
    bTriggered = false;
    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );
}

void ALGChasingObstacleTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if ((bTriggerOnlyOnce && bTriggered) || !OtherActor)
    {
        return;
    }

    ASpaceLightPawn* SpacePawn =
        Cast<ASpaceLightPawn>(OtherActor);

    if (!SpacePawn)
    {
        return;
    }

    for (ALGChasingAnimatedObstacle* Obstacle : TargetObstacles)
    {
        if (Obstacle)
        {
            Obstacle->ActivateObstacle();
        }
    }

    if (ActivationSound) UGameplayStatics::PlaySound2D(this, ActivationSound);
    bTriggered = true;

    if (bTriggerOnlyOnce)
    {
        TriggerBox->SetCollisionEnabled(
            ECollisionEnabled::NoCollision
        );
    }
}
