#include "LGSpaceBackground.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

ASpaceBackground::ASpaceBackground()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    StarField = CreateDefaultSubobject<UInstancedStaticMeshComponent>(
        TEXT("StarField")
    );
    StarField->SetupAttachment(SceneRoot);
    StarField->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StarField->SetGenerateOverlapEvents(false);
    StarField->SetCastShadow(false);
    StarField->SetMobility(EComponentMobility::Movable);
}

void ASpaceBackground::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RebuildStars();
}

void ASpaceBackground::BeginPlay()
{
    Super::BeginPlay();

    ResolvePlayerView();
    RebuildStars();
    InitializeRuntimeMaterials();
}

void ASpaceBackground::ResolvePlayerView()
{
    PlayerController = UGameplayStatics::GetPlayerController(this, 0);
    CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);

    if (!CameraManager)
    {
        return;
    }

    InitialCameraLocation = CameraManager->GetCameraLocation();
    InitialCameraRotation = CameraManager->GetCameraRotation();

    bViewInitialized = true;
}

void ASpaceBackground::RebuildStars()
{
    if (!StarField)
    {
        return;
    }

    StarField->ClearInstances();
    StarField->InstancingRandomSeed = StarSeed;
    StarPositions.Reset();

    if (!StarField->GetStaticMesh())
    {
        return;
    }

    FRandomStream Random(StarSeed);
    const int32 SafeCount = FMath::Clamp(StarCount, 0, 1000);

    StarPositions.Reserve(SafeCount);

    for (int32 Index = 0; Index < SafeCount; ++Index)
    {
        const FVector Star(
            Random.FRandRange(-1.0f, 1.0f),
            Random.FRandRange(-1.0f, 1.0f),
            Random.FRandRange(0.8f, 1.8f)
        );

        StarPositions.Add(Star);

        const FTransform PreviewTransform(
            FQuat::Identity,
            FVector(
                StarDistance,
                Star.X * StarDistance * 0.5f,
                Star.Y * StarDistance * 0.5f
            ),
            FVector(Star.Z * FMath::Max(0.02f, StarSize))
        );

        StarField->AddInstance(PreviewTransform);
    }
}

void ASpaceBackground::InitializeRuntimeMaterials()
{
    bStarParametersReady = false;
    StarMID = nullptr;

    if (StarField && StarField->GetNumMaterials() > 0)
    {
        StarMID = StarField->CreateDynamicMaterialInstance(0);
    }
}

float ASpaceBackground::GetViewportAspectRatio() const
{
    if (!PlayerController)
    {
        return 16.0f / 9.0f;
    }

    int32 Width = 0;
    int32 Height = 0;
    PlayerController->GetViewportSize(Width, Height);

    if (Width <= 0 || Height <= 0)
    {
        return 16.0f / 9.0f;
    }

    return static_cast<float>(Width) /
        static_cast<float>(Height);
}

void ASpaceBackground::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!CameraManager)
    {
        ResolvePlayerView();

        if (!CameraManager)
        {
            return;
        }
    }

    if (!bViewInitialized)
    {
        ResolvePlayerView();

        if (!bViewInitialized)
        {
            return;
        }
    }

    const FVector CameraLocation = CameraManager->GetCameraLocation();
    const FRotator CameraRotation = CameraManager->GetCameraRotation();
    const float FOV = CameraManager->GetFOVAngle();

    if (!StarField)
    {
        return;
    }

    StarField->SetVisibility(ShowStars, true);
    StarField->SetWorldLocationAndRotation(
        CameraLocation,
        CameraRotation
    );

    if (StarMID && (!bStarParametersReady || AppliedBrightness != StarBrightness || AppliedSpeed != TwinkleSpeed))
    {
        AppliedBrightness = StarBrightness;
        AppliedSpeed = TwinkleSpeed;
        bStarParametersReady = true;
        StarMID->SetScalarParameterValue(
            TEXT("Brightness"),
            StarBrightness
        );

        StarMID->SetScalarParameterValue(
            TEXT("Speed"),
            TwinkleSpeed
        );
    }

    const float Distance = FMath::Max(1000.0f, StarDistance);
    const float Width =
        Distance *
        FMath::Tan(FMath::DegreesToRadians(FOV * 0.5f)) *
        FMath::Max(0.1f, StarSpreadMultiplier);

    const float Height =
        Width / FMath::Max(0.5f, GetViewportAspectRatio());

    const FVector CameraTravel =
        CameraLocation - InitialCameraLocation;

    const FVector InitialRight =
        FRotationMatrix(InitialCameraRotation).GetScaledAxis(EAxis::Y);

    const FVector InitialUp =
        FRotationMatrix(InitialCameraRotation).GetScaledAxis(EAxis::Z);

    const float DriftX =
        FVector::DotProduct(CameraTravel, InitialRight) *
        StarParallaxAmount;

    const float DriftY =
        FVector::DotProduct(CameraTravel, InitialUp) *
        StarParallaxAmount;

    auto Wrap = [](float Value, float Extent)
    {
        if (Extent <= KINDA_SMALL_NUMBER)
        {
            return 0.0f;
        }

        return Value -
            FMath::FloorToFloat(
                (Value + Extent) / (2.0f * Extent)
            ) *
            2.0f *
            Extent;
    };

    StarTransforms.Reset(StarPositions.Num());
    for (int32 Index = 0; Index < StarPositions.Num(); ++Index)
    {
        const FVector& Star = StarPositions[Index];

        const FTransform InstanceTransform(
            FQuat::Identity,
            FVector(
                Distance,
                Wrap(Star.X * Width - DriftX, Width),
                Wrap(Star.Y * Height - DriftY, Height)
            ),
            FVector(Star.Z * FMath::Max(0.02f, StarSize))
        );


        StarTransforms.Add(InstanceTransform);
    }
    if (!StarTransforms.IsEmpty())
        StarField->BatchUpdateInstancesTransforms(0, StarTransforms, false, true, true);
}
