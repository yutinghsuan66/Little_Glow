#include "LGEnvironmentManager.h"

#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"

namespace
{
void ConfigureDistantPlants(UInstancedStaticMeshComponent& Plants)
{
    const UStaticMesh* Asset = Plants.GetStaticMesh();
    if (!Asset || (Asset->GetFName() != TEXT("SM_weathered") && Asset->GetFName() != TEXT("SM_Flower"))) return;
    if (Asset->GetNumLODs() > 1 && Plants.GetLODDistanceScale() == 1.f)
        Plants.SetLODDistanceScale(1.12f);

    int32 Start = 0, End = 0;
    Plants.GetCullDistances(Start, End);
    if (!Start && !End && Plants.LDMaxDrawDistance == 0.f)
    {
        double Radius = 0.;
        for (int32 Index = 0; Index < Plants.GetInstanceCount(); ++Index)
        {
            FTransform Transform;
            if (!Plants.GetInstanceTransform(Index, Transform, true)) return;
            Radius = FMath::Max(Radius, Asset->GetBounds().TransformBy(Transform).SphereRadius);
        }
        if (Radius <= 0. || Radius > 500.) return;
        End = FMath::CeilToInt(FMath::Max(8000., Radius * 100.));
        Plants.SetCullDistances(End * 4 / 5, End);
    }
    UE_LOG(LogTemp, Display, TEXT("Plant %s instances=%d LODs=%d scale=%.2f end=%d"),
        *Asset->GetName(), Plants.GetInstanceCount(), Asset->GetNumLODs(), Plants.GetLODDistanceScale(), End);
}
}

ALGEnvironmentManager::ALGEnvironmentManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ALGEnvironmentManager::BeginPlay()
{
    Super::BeginPlay();
    GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ALGEnvironmentManager::BuildDecorationBatches);
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Plants(*It);
        for (auto* Plant : Plants)
        {
            ConfigureDistantPlants(*Plant);
        }
    }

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
void ALGEnvironmentManager::BuildDecorationBatches()
{
    int32 Found = 0;
    TSet<ULevel*> Owners;
    TMap<AActor*, int32> Membership;
    for (const FEnvironmentGroup& Group : EnvironmentGroups)
        for (AActor* Actor : Group.Actors)
            if (IsValid(Actor)) ++Membership.FindOrAdd(Actor);

    FEnvironmentGroup Permanent;
    Permanent.GroupName = TEXT("PermanentScenery");
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        const UStaticMesh* StaticMesh = It->GetStaticMeshComponent()->GetStaticMesh();
        if (!StaticMesh || (StaticMesh->GetFName() != TEXT("SM_01_Reef_Mass") && StaticMesh->GetFName() != TEXT("SM_weathered"))) continue;
        ++Found;
        Owners.Add(It->GetLevel());
        if (!Membership.Contains(*It) && !It->IsHidden())
        {
            Permanent.Actors.Add(*It);
            Membership.Add(*It, 1);
        }
    }
    TArray<const FEnvironmentGroup*> Scenery;
    for (const auto& Group : EnvironmentGroups) Scenery.Add(&Group);
    Scenery.Add(&Permanent);
    TMap<FString, TArray<UStaticMeshComponent*>> Batches;
    for (const FEnvironmentGroup* Set : Scenery)
    {
        const auto& Group = *Set;
        for (AActor* Actor : Group.Actors)
        {
            if (!IsValid(Actor) || Actor->GetClass() != AStaticMeshActor::StaticClass() ||
                Membership.FindRef(Actor) != 1 || !Actor->Tags.IsEmpty() || Actor->GetAttachParentActor()) continue;
            auto* Mesh = CastChecked<AStaticMeshActor>(Actor)->GetStaticMeshComponent();
            if (!Mesh || !Mesh->GetStaticMesh() || Mesh->Mobility != EComponentMobility::Static ||
                !Mesh->IsVisible() || Mesh->bHiddenInGame || Mesh->bVisibleInSceneCaptureOnly ||
                !Mesh->ComponentTags.IsEmpty() || Mesh->bRenderCustomDepth ||
                Mesh->LDMaxDrawDistance > 0 || Mesh->GetComponentTransform().GetDeterminant() <= 0) continue;
            const FName Asset = Mesh->GetStaticMesh()->GetFName();
            if (Asset != TEXT("SM_01_Reef_Mass") && Asset != TEXT("SM_weathered")) continue;
            const FVector Position = Mesh->GetComponentLocation();
            FString Key = FString::Printf(TEXT("%s/%s/%d/%d/%d/%d"),
                *Group.GroupName.ToString(), *Mesh->GetStaticMesh()->GetPathName(),
                FMath::FloorToInt(Position.X / 2500.), FMath::FloorToInt(Position.Z / 2500.),
                int32(Mesh->CastShadow), int32(Mesh->bReceivesDecals));
            for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
                Key += TEXT("/") + GetPathNameSafe(Mesh->GetMaterial(Slot));
            Key += TEXT("/") + GetPathNameSafe(Actor->GetLevel());
            Batches.FindOrAdd(Key).Add(Mesh);
        }
    }
    UE_LOG(LogTemp, Display, TEXT("Decoration candidates %d levels %d groups %d"),Found, Owners.Num(), Batches.Num());
    int32 Count = 0, Eligible = 0, Small = 0, Created = 0;
    for (auto& Entry : Batches)
    {
        auto& Sources = Entry.Value;
        Eligible += Sources.Num();
        if (Sources.Num() < 3) { Small += Sources.Num(); continue; }
        auto* First = Sources[0];
        auto* Batch = NewObject<UInstancedStaticMeshComponent>(First->GetOwner(), NAME_None, RF_Transient);
        Batch->SetMobility(EComponentMobility::Static);
        Batch->SetWorldLocation(First->GetComponentLocation());
        Batch->SetStaticMesh(First->GetStaticMesh());
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(First->CastShadow);
        Batch->SetReceivesDecals(First->bReceivesDecals);
        Batch->SetLightingChannels(First->LightingChannels.bChannel0, First->LightingChannels.bChannel1, First->LightingChannels.bChannel2);
        for (int32 Slot = 0; Slot < First->GetNumMaterials(); ++Slot)
            Batch->SetMaterial(Slot, First->GetMaterial(Slot));
        TArray<FTransform> Transforms;
        for (auto* Source : Sources) Transforms.Add(Source->GetComponentTransform());
        Batch->AddInstances(Transforms, false, true, false);
        ConfigureDistantPlants(*Batch);
        Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount() != Sources.Num())
        {
            Batch->DestroyComponent();
            continue;
        }
        for (auto* Source : Sources) Source->SetVisibility(false, false);
        ++Created;
        Count += Sources.Num();
    }
    UE_LOG(LogTemp, Display, TEXT("Decoration batches=%d filtered=%d small=%d failed=%d"), Created, Found - Eligible, Small, Eligible - Small - Count);
    UE_LOG(LogTemp, Display, TEXT("LittleGlow batched %d static decorations"), Count);
}
