#include "LGWaterContactTrigger.h"

#include "LGSpaceLightPawn.h"
#include "Components/BoxComponent.h"

ALGWaterContactTrigger::ALGWaterContactTrigger()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetBoxExtent(FVector(100.0f, 250.0f, 250.0f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this, &ALGWaterContactTrigger::HandleBeginOverlap);
}

void ALGWaterContactTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    ASpaceLightPawn* Pawn = Cast<ASpaceLightPawn>(OtherActor);
    if (!Pawn || OtherComponent != Pawn->GetRootComponent()) return;
    RefreshForPawn(Pawn);
}

void ALGWaterContactTrigger::RefreshForPawn(ASpaceLightPawn* Pawn)
{
    if (!Pawn || !TriggerBox->IsOverlappingComponent(Cast<UPrimitiveComponent>(Pawn->GetRootComponent()))) return;
    for (AActor* WaterActor : WaterSurfaceActors)
    {
        Pawn->RegisterWaterSurfaceActor(WaterActor);
    }
    if (!Pawn->SetWaterContactAllowed(bAllowWaterContact))
    {
        PendingPawn = Pawn;
        SetActorTickEnabled(true);
    }
    else
    {
        PendingPawn.Reset();
        SetActorTickEnabled(false);
    }
}

void ALGWaterContactTrigger::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ASpaceLightPawn* Pawn = PendingPawn.Get();
    if (!Pawn || !TriggerBox->IsOverlappingComponent(Cast<UPrimitiveComponent>(Pawn->GetRootComponent())))
    {
        PendingPawn.Reset();
        SetActorTickEnabled(false);
        return;
    }
    RefreshForPawn(Pawn);
}
