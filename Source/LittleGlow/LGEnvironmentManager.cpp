#include "LGEnvironmentManager.h"

ALGEnvironmentManager::ALGEnvironmentManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ALGEnvironmentManager::BeginPlay()
{
    Super::BeginPlay();

    if (CurrentEnvironment.IsNone())
    {
        ResetToInitialEnvironment();
    }
    else
    {
        SetActiveEnvironment(CurrentEnvironment);
    }
}

void ALGEnvironmentManager::ResetToInitialEnvironment()
{
    if (!InitialEnvironment.IsNone())
    {
        SetActiveEnvironment(InitialEnvironment);
    }
}

void ALGEnvironmentManager::SetActiveEnvironment(FName EnvironmentName)
{
    if (EnvironmentName.IsNone())
    {
        return;
    }

    CurrentEnvironment = EnvironmentName;
    ApplyEnvironmentVisibility(EnvironmentName);
}

void ALGEnvironmentManager::ApplyEnvironmentVisibility(
    FName ActiveEnvironmentName)
{

    TSet<AActor*> ManagedActors;
    TSet<AActor*> VisibleActors;
    for (const FEnvironmentGroup& Group : EnvironmentGroups)
    {
        for (AActor* Actor : Group.Actors)
        {
            if (!IsValid(Actor)) continue;
            ManagedActors.Add(Actor);
            if (Group.GroupName == ActiveEnvironmentName)
            {
                VisibleActors.Add(Actor);
            }
        }
    }
    for (AActor* Actor : ManagedActors)
    {
        Actor->SetActorHiddenInGame(!VisibleActors.Contains(Actor));
    }
}
