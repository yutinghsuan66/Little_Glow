#include "LGLightOrb.h"

#include "LGSpaceLightPawn.h"
#include "LGForegroundCompositor.h"
#include "EngineUtils.h"

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ALGLightOrb::ALGLightOrb()
{
    PrimaryActorTick.bCanEverTick = true;

    PickupCollision = CreateDefaultSubobject<USphereComponent>(
        TEXT("PickupCollision")
    );
    RootComponent = PickupCollision;
    PickupCollision->InitSphereRadius(45.0f);
    PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
    PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    PickupCollision->SetGenerateOverlapEvents(true);

    OrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbMesh"));
    OrbMesh->bEditableWhenInherited = true;
    OrbMesh->SetupAttachment(PickupCollision);
    OrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OrbMesh->SetGenerateOverlapEvents(false);
    OrbMesh->SetCastShadow(false);
    OrbMesh->SetRelativeScale3D(FVector(0.6f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(
        TEXT("/Engine/BasicShapes/Sphere.Sphere")
    );

    if (SphereMesh.Succeeded())
    {
        OrbMesh->SetStaticMesh(SphereMesh.Object);
    }
}

void ALGLightOrb::BeginPlay()
{
    Super::BeginPlay();

    PickupCollision->OnComponentBeginOverlap.AddDynamic(
        this,
        &ALGLightOrb::HandleBeginOverlap
    );

    if (OrbMesh)
    {
        InitialOrbScale = OrbMesh->GetRelativeScale3D();
    }

    ResetOrb();
}

void ALGLightOrb::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bConsumed)
    {
        TickAbsorption(DeltaTime);
        return;
    }

    ASpaceLightPawn* SpacePawn = Cast<ASpaceLightPawn>(
        UGameplayStatics::GetPlayerPawn(this, 0)
    );

    if (SpacePawn && IsTouchingSpacePawn(SpacePawn))
    {
        TryConsume(SpacePawn);
    }
}

void ALGLightOrb::ResetOrb()
{
    for (FAbsorptionMote& Mote : AbsorptionMotes)
    {
        if (UStaticMeshComponent* MoteMesh = Mote.Mesh.Get())
        {
            for (TActorIterator<ALGForegroundCompositor> It(GetWorld()); It; ++It)
            {
                It->UnregisterDynamicMesh(MoteMesh);
            }
            MoteMesh->DestroyComponent();
        }
    }

    AbsorptionMotes.Reset();
    AbsorptionTarget.Reset();
    AbsorptionElapsed = 0.0f;
    AppliedEnergyAmount = 0.0f;
    bConsumed = false;

    if (OrbMesh)
    {
        OrbMesh->SetRelativeScale3D(InitialOrbScale);
        OrbMesh->SetVisibility(true, true);
    }

    SetActorEnableCollision(true);

    if (PickupCollision)
    {
        PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        PickupCollision->SetGenerateOverlapEvents(true);
    }

    SetActorTickEnabled(true);
}

bool ALGLightOrb::IsTouchingSpacePawn(
    const ASpaceLightPawn* SpacePawn) const
{
    if (!SpacePawn || !PickupCollision)
    {
        return false;
    }

    const UCapsuleComponent* PawnCapsule =
        Cast<UCapsuleComponent>(SpacePawn->GetRootComponent());

    if (!PawnCapsule)
    {
        return false;
    }

    const FVector OrbCenter = PickupCollision->GetComponentLocation();
    const FVector CapsuleCenter = PawnCapsule->GetComponentLocation();

    const float CapsuleRadius = PawnCapsule->GetScaledCapsuleRadius();
    const float CapsuleHalfHeight = PawnCapsule->GetScaledCapsuleHalfHeight();
    const float SegmentHalfLength = FMath::Max(
        0.0f,
        CapsuleHalfHeight - CapsuleRadius
    );

    const FVector CapsuleAxis = PawnCapsule->GetUpVector();
    const FVector SegmentStart =
        CapsuleCenter - CapsuleAxis * SegmentHalfLength;
    const FVector SegmentEnd =
        CapsuleCenter + CapsuleAxis * SegmentHalfLength;

    const FVector ClosestPoint = FMath::ClosestPointOnSegment(
        OrbCenter,
        SegmentStart,
        SegmentEnd
    );

    const float CombinedRadius =
        PickupCollision->GetScaledSphereRadius() + CapsuleRadius;

    return FVector::DistSquared(OrbCenter, ClosestPoint) <=
        FMath::Square(CombinedRadius);
}

void ALGLightOrb::TryConsume(ASpaceLightPawn* SpacePawn)
{
    if (!SpacePawn || bConsumed)
    {
        return;
    }

    bConsumed = true;
    if (PickupSound) UGameplayStatics::PlaySound2D(this, PickupSound);
    AbsorptionTarget = SpacePawn;
    AbsorptionElapsed = 0.0f;
    AppliedEnergyAmount = 0.0f;

    SetActorEnableCollision(false);

    if (PickupCollision)
    {
        PickupCollision->SetGenerateOverlapEvents(false);
        PickupCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (!OrbMesh || !OrbMesh->GetStaticMesh())
    {
        SetActorTickEnabled(false);
        return;
    }

    AbsorptionOrigin = OrbMesh->GetComponentLocation();
    InitialOrbScale = OrbMesh->GetRelativeScale3D();

    OrbMesh->SetVisibility(true, true);

    constexpr int32 MoteCount = 24;
    AbsorptionMotes.Reset();
    AbsorptionMotes.Reserve(MoteCount);

    for (int32 Index = 0; Index < MoteCount; ++Index)
    {
        UStaticMeshComponent* MoteMesh =
            NewObject<UStaticMeshComponent>(this);

        if (!MoteMesh)
        {
            continue;
        }

        AddInstanceComponent(MoteMesh);
        MoteMesh->SetupAttachment(PickupCollision);
        MoteMesh->SetMobility(EComponentMobility::Movable);
        MoteMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        MoteMesh->SetGenerateOverlapEvents(false);
        MoteMesh->SetCastShadow(false);
        MoteMesh->SetStaticMesh(OrbMesh->GetStaticMesh());

        for (int32 MaterialIndex = 0;
             MaterialIndex < OrbMesh->GetNumMaterials();
             ++MaterialIndex)
        {
            MoteMesh->SetMaterial(
                MaterialIndex,
                OrbMesh->GetMaterial(MaterialIndex)
            );
        }

        MoteMesh->ComponentTags.AddUnique(TEXT("AlwaysVisibleLightOrb"));
        MoteMesh->RegisterComponent();
        for (TActorIterator<ALGForegroundCompositor> It(GetWorld()); It; ++It)
        {
            It->RegisterDynamicMesh(MoteMesh);
        }

        const float Angle =
            (2.0f * PI * static_cast<float>(Index) /
             static_cast<float>(MoteCount)) +
            FMath::FRandRange(-0.16f, 0.16f);

        const float ScatterDistance =
            FMath::FRandRange(45.0f, 95.0f);

        FAbsorptionMote Mote;
        Mote.Mesh = MoteMesh;
        Mote.ScatterOffset = FVector(
            FMath::Cos(Angle) * ScatterDistance,
            0.0f,
            FMath::Sin(Angle) * ScatterDistance
        );
        Mote.Delay = FMath::FRandRange(0.0f, 0.12f);
        Mote.Size = FMath::FRandRange(0.70f, 1.20f);

        MoteMesh->SetWorldLocation(AbsorptionOrigin);
        MoteMesh->SetWorldRotation(OrbMesh->GetComponentRotation());
        MoteMesh->SetWorldScale3D(
            OrbMesh->GetComponentScale() * (ParticleScale * Mote.Size)
        );
        MoteMesh->SetVisibility(false, true);

        AbsorptionMotes.Add(Mote);
    }
}

void ALGLightOrb::TickAbsorption(float DeltaTime)
{
    constexpr float CoreShrinkDuration = 0.28f;
    constexpr float ScatterDuration = 0.42f;
    constexpr float FlyDuration = 1.18f;
    constexpr float TotalDuration = 2.0f;

    AbsorptionElapsed += DeltaTime;

    if (OrbMesh)
    {
        const float CoreT = FMath::Clamp(
            AbsorptionElapsed / CoreShrinkDuration,
            0.0f,
            1.0f
        );

        const float CoreEase =
            CoreT * CoreT * (3.0f - 2.0f * CoreT);

        OrbMesh->SetRelativeScale3D(
            InitialOrbScale * (1.0f - CoreEase)
        );

        if (CoreT >= 1.0f)
        {
            OrbMesh->SetVisibility(false, true);
        }
    }

    FVector BeamTarget = AbsorptionOrigin;

    if (ASpaceLightPawn* SpacePawn = AbsorptionTarget.Get())
    {
        bool bFoundConfiguredTarget = false;

        if (!AbsorptionTargetComponentName.IsNone())
        {
            TArray<USceneComponent*> Components;
            SpacePawn->GetComponents(Components);

            for (USceneComponent* Component : Components)
            {
                if (!Component ||
                    Component->GetFName() != AbsorptionTargetComponentName)
                {
                    continue;
                }

                BeamTarget =
                    Component->GetComponentTransform().TransformPosition(
                        AbsorptionTargetOffset
                    );

                bFoundConfiguredTarget = true;
                break;
            }
        }

        if (!bFoundConfiguredTarget)
        {
            if (USpotLightComponent* SpotLight =
                SpacePawn->FindComponentByClass<USpotLightComponent>())
            {
                BeamTarget = SpotLight->GetComponentLocation();
            }
            else
            {
                BeamTarget = SpacePawn->GetActorLocation();
            }
        }
    }

    float RecoveryProgressSum = 0.0f;
    int32 RecoveryMoteCount = 0;

    for (FAbsorptionMote& Mote : AbsorptionMotes)
    {
        UStaticMeshComponent* MoteMesh = Mote.Mesh.Get();
        if (!MoteMesh)
        {
            continue;
        }

        ++RecoveryMoteCount;

        const float LocalTime =
            AbsorptionElapsed -
            CoreShrinkDuration -
            Mote.Delay;

        if (LocalTime < 0.0f)
        {
            MoteMesh->SetVisibility(false, true);
            continue;
        }

        MoteMesh->SetVisibility(true, true);

        const FVector ScatterEnd =
            AbsorptionOrigin + Mote.ScatterOffset;

        FVector CurrentLocation = AbsorptionOrigin;
        float ScaleMultiplier = 1.0f;

        if (LocalTime < ScatterDuration)
        {
            const float ScatterT = FMath::Clamp(
                LocalTime / ScatterDuration,
                0.0f,
                1.0f
            );

            const float ScatterEase =
                1.0f -
                FMath::Pow(1.0f - ScatterT, 3.0f);

            CurrentLocation = FMath::Lerp(
                AbsorptionOrigin,
                ScatterEnd,
                ScatterEase
            );

            ScaleMultiplier = FMath::Lerp(
                0.25f,
                1.0f,
                ScatterEase
            );
        }
        else
        {
            const float FlyT = FMath::Clamp(
                (LocalTime - ScatterDuration) / FlyDuration,
                0.0f,
                1.0f
            );

            const float FlyEase =
                FlyT * FlyT * (3.0f - 2.0f * FlyT);

            RecoveryProgressSum += FlyEase;

            CurrentLocation = FMath::Lerp(
                ScatterEnd,
                BeamTarget,
                FlyEase
            );

            const float ArcSign =
                Mote.ScatterOffset.Z >= 0.0f ? 1.0f : -1.0f;

            const float ArcHeight =
                38.0f +
                Mote.ScatterOffset.Size() * 0.28f;

            CurrentLocation +=
                FVector::UpVector *
                ArcSign *
                FMath::Sin(FlyT * PI) *
                ArcHeight;

            ScaleMultiplier = FMath::Lerp(
                1.0f,
                0.18f,
                FMath::Clamp(
                    (FlyT - 0.72f) / 0.28f,
                    0.0f,
                    1.0f
                )
            );
        }

        MoteMesh->SetWorldLocation(CurrentLocation);
        MoteMesh->SetWorldScale3D(
            InitialOrbScale *
            (ParticleScale * Mote.Size * ScaleMultiplier)
        );
    }

    if (ASpaceLightPawn* SpacePawn = AbsorptionTarget.Get())
    {
        float RecoveryProgress = 0.0f;

        if (RecoveryMoteCount > 0)
        {
            RecoveryProgress = FMath::Clamp(
                RecoveryProgressSum /
                    static_cast<float>(RecoveryMoteCount),
                0.0f,
                1.0f
            );
        }
        else
        {
            const float RecoveryT = FMath::Clamp(
                (AbsorptionElapsed -
                 CoreShrinkDuration -
                 ScatterDuration) /
                    FlyDuration,
                0.0f,
                1.0f
            );

            RecoveryProgress =
                RecoveryT * RecoveryT * (3.0f - 2.0f * RecoveryT);
        }

        const float TargetAppliedEnergy =
            EnergyAmount * RecoveryProgress;

        const float EnergyDelta = FMath::Max(
            0.0f,
            TargetAppliedEnergy - AppliedEnergyAmount
        );

        if (EnergyDelta > KINDA_SMALL_NUMBER)
        {
            SpacePawn->AddLightEnergy(EnergyDelta);
            AppliedEnergyAmount += EnergyDelta;
        }
    }

    if (AbsorptionElapsed < TotalDuration)
    {
        return;
    }

    if (ASpaceLightPawn* SpacePawn = AbsorptionTarget.Get())
    {
        const float RemainingEnergy = FMath::Max(
            0.0f,
            EnergyAmount - AppliedEnergyAmount
        );

        if (RemainingEnergy > KINDA_SMALL_NUMBER)
        {
            SpacePawn->AddLightEnergy(RemainingEnergy);
            AppliedEnergyAmount += RemainingEnergy;
        }
    }

    for (FAbsorptionMote& Mote : AbsorptionMotes)
    {
        if (UStaticMeshComponent* MoteMesh = Mote.Mesh.Get())
        {
            for (TActorIterator<ALGForegroundCompositor> It(GetWorld()); It; ++It)
            {
                It->UnregisterDynamicMesh(MoteMesh);
            }
            MoteMesh->DestroyComponent();
        }
    }

    AbsorptionMotes.Reset();
    AbsorptionTarget.Reset();

    if (OrbMesh)
    {
        OrbMesh->SetRelativeScale3D(InitialOrbScale);
        OrbMesh->SetVisibility(false, true);
    }

    SetActorTickEnabled(false);
}

void ALGLightOrb::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    TryConsume(Cast<ASpaceLightPawn>(OtherActor));
}
