#include "LGEnvironmentTransitionTrigger.h"

#include "LGEnvironmentManager.h"
#include "LGSpaceLightPawn.h"

#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

ALGEnvironmentTransitionTrigger::ALGEnvironmentTransitionTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;

    TriggerBox->SetBoxExtent(FVector(100.0f, 200.0f, 200.0f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);

    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGEnvironmentTransitionTrigger::HandleBeginOverlap
    );
}

void ALGEnvironmentTransitionTrigger::BeginPlay()
{
    Super::BeginPlay();

    if (!EnvironmentManager)
    {
        EnvironmentManager = Cast<ALGEnvironmentManager>(
            UGameplayStatics::GetActorOfClass(
                this,
                ALGEnvironmentManager::StaticClass()
            )
        );
    }
}

void ALGEnvironmentTransitionTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if ((bTriggerOnlyOnce && bTriggered) ||
        !EnvironmentManager ||
        TargetEnvironment.IsNone())
    {
        return;
    }

    ASpaceLightPawn* SpacePawn = Cast<ASpaceLightPawn>(OtherActor);

    if (!SpacePawn)
    {
        return;
    }

    EnvironmentManager->SetActiveEnvironment(TargetEnvironment);

    bTriggered = true;
}
