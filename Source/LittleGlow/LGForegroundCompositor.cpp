#include "LGForegroundCompositor.h"
#include "LGSpaceLightPawn.h"
#include "Kismet/KismetRenderingLibrary.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SceneView.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"

ALGForegroundCompositor::ALGForegroundCompositor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    ForegroundCapture =
        CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("ForegroundCapture"));
    ForegroundCapture->SetupAttachment(SceneRoot);
    ForegroundCapture->PrimitiveRenderMode =
        ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    ForegroundCapture->CaptureSource =
        ESceneCaptureSource::SCS_SceneColorHDR;
    ForegroundCapture->CompositeMode =
        ESceneCaptureCompositeMode::SCCM_Overwrite;
    ForegroundCapture->bCaptureEveryFrame = false;
    ForegroundCapture->bCaptureOnMovement = false;

    ForegroundFillLight =
        CreateDefaultSubobject<UPointLightComponent>(TEXT("ForegroundFillLight"));
    ForegroundFillLight->SetupAttachment(SceneRoot);
    ForegroundFillLight->SetCastShadows(false);
    ForegroundFillLight->SetUseInverseSquaredFalloff(false);
    ForegroundFillLight->SetLightFalloffExponent(0.0f);
    ForegroundFillLight->SetLightingChannels(false, false, true);

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> CompositeMat(
        TEXT("/Game/Materials/M_ForegroundCompositePP.M_ForegroundCompositePP"));

    if (CompositeMat.Succeeded())
    {
        CompositeMaterial = CompositeMat.Object;
    }
}

void ALGForegroundCompositor::SetSceneOcclusion(UTextureRenderTarget2D* SceneDepth, bool bEnabled)
{
    OcclusionSceneDepth = SceneDepth;
    bSceneOcclusionEnabled = bEnabled && SceneDepth;
}

void ALGForegroundCompositor::BeginPlay()
{
    Super::BeginPlay();
}

void ALGForegroundCompositor::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    if (PlayerCamera.IsValid() && CompositeMID)
    {
        PlayerCamera->AddOrUpdateBlendable(CompositeMID, 0.0f);
    }

    for (UMeshComponent* Mesh : CaptureOnlyMeshes)
    {
        if (Mesh)
        {
            Mesh->SetVisibleInSceneCaptureOnly(false);
            Mesh->SetLightingChannels(true, false, false);
        }
    }

    Super::EndPlay(EndPlayReason);
}

void ALGForegroundCompositor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (const ASpaceLightPawn* Dog = Cast<ASpaceLightPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (Dog->IsLevelTransitionActive() || Dog->IsFadingToCheckpoint())
        {
            if (CompositeMID) CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.f);
            if (ForegroundRenderTarget)
                UKismetRenderingLibrary::ClearRenderTarget2D(this, ForegroundRenderTarget, FLinearColor::Transparent);
            return;
        }
    }

    if (!bInitialized)
    {
        TryInitialize();
        return;
    }

    UpdateCaptureFromCamera();
    UpdateScreenSpaceBeam();

    if (ForegroundFillLight)
    {
        ForegroundFillLight->SetIntensity(FMath::Max(0.0f, ForegroundFillIntensity));
        ForegroundFillLight->SetAttenuationRadius(FMath::Max(100.0f, ForegroundFillRadius));
    }

    if (ForegroundCapture)
    {
        ForegroundCapture->CaptureScene();
    }
}

void ALGForegroundCompositor::TryInitialize()
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!PlayerPawn)
    {
        return;
    }

    UCameraComponent* Camera =
        PlayerPawn->FindComponentByClass<UCameraComponent>();

    USpotLightComponent* SpotLight =
        PlayerPawn->FindComponentByClass<USpotLightComponent>();

    if (!Camera || !SpotLight)
    {
        return;
    }

    if (!CompositeMaterial)
    {
        CompositeMaterial = LoadObject<UMaterialInterface>(
            nullptr,
            TEXT("/Game/Materials/M_ForegroundCompositePP.M_ForegroundCompositePP"));
    }

    if (!CompositeMaterial)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("LGForegroundCompositor: M_ForegroundCompositePP was not found."));
        return;
    }

    if (ObstacleTag == FName(TEXT("FlashlightObstacle")))
    {
        if (UMaterialInterface* DepthMaterial = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Materials/M_ForegroundOccludedPP.M_ForegroundOccludedPP")))
        {
            CompositeMaterial = DepthMaterial;
            ForegroundCapture->CaptureSource = SCS_SceneColorSceneDepth;
            bUsesRevealDepth = true;
        }
    }

    PlayerCamera = Camera;
    PlayerSpotLight = SpotLight;

    ForegroundRenderTarget =
        NewObject<UTextureRenderTarget2D>(this, TEXT("ForegroundRenderTarget"));

    if (!ForegroundRenderTarget)
    {
        return;
    }

    const int32 Width = FMath::Max(256, RenderTargetWidth);
    const int32 Height = FMath::Max(256, RenderTargetHeight);

    ForegroundRenderTarget->ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
    ForegroundRenderTarget->InitCustomFormat(
        Width,
        Height,
        PF_FloatRGBA,
        false);
    ForegroundRenderTarget->UpdateResourceImmediate(true);

    ForegroundCapture->TextureTarget = ForegroundRenderTarget;
    ForegroundCapture->ShowFlags.SetAtmosphere(false);
    ForegroundCapture->ShowFlags.SetFog(false);
    ForegroundCapture->ShowFlags.SetVolumetricFog(false);
    ForegroundCapture->ShowFlags.SetSkyLighting(false);
    ForegroundCapture->ShowFlags.SetLumenGlobalIllumination(false);
    ForegroundCapture->ShowFlags.SetLumenReflections(false);

    ForegroundCapture->AttachToComponent(
        Camera,
        FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    ForegroundCapture->SetRelativeLocation(FVector::ZeroVector);
    ForegroundCapture->SetRelativeRotation(FRotator::ZeroRotator);

    ForegroundFillLight->AttachToComponent(
        Camera,
        FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    ForegroundFillLight->SetRelativeLocation(FVector::ZeroVector);
    ForegroundFillLight->SetRelativeRotation(FRotator::ZeroRotator);
    ForegroundFillLight->SetIntensity(FMath::Max(0.0f, ForegroundFillIntensity));
    ForegroundFillLight->SetAttenuationRadius(FMath::Max(100.0f, ForegroundFillRadius));
    ForegroundFillLight->SetLightingChannels(false, false, true);

    CompositeMID =
        UMaterialInstanceDynamic::Create(CompositeMaterial, this);

    if (!CompositeMID)
    {
        return;
    }

    CompositeMID->SetTextureParameterValue(
        TEXT("ForegroundTexture"),
        ForegroundRenderTarget);

    CompositeMID->SetScalarParameterValue(
        TEXT("BeamFeather"),
        BeamScreenFeather);

    CompositeMID->SetScalarParameterValue(
        TEXT("BeamEnabled"),
        0.0f);

    Camera->AddOrUpdateBlendable(CompositeMID, 1.0f);

    ConfigureForegroundObjects();
    UpdateCaptureFromCamera();
    UpdateScreenSpaceBeam();

    AddTickPrerequisiteActor(PlayerPawn);

    bInitialized = true;
    ForegroundCapture->CaptureScene();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("LGForegroundCompositor: initialized 2D screen-space reveal. Obstacles = %d"),
        CaptureOnlyMeshes.Num());
}

void ALGForegroundCompositor::RegisterDynamicMesh(UMeshComponent* Mesh)
{
    if (!IsValid(Mesh) || !ForegroundCapture ||
        (!Mesh->ComponentHasTag(ObstacleTag) &&
         !(Mesh->GetOwner() && Mesh->GetOwner()->ActorHasTag(ObstacleTag))))
    {
        return;
    }
    Mesh->SetVisibleInSceneCaptureOnly(true);
    Mesh->SetLightingChannels(false, false, true);
    ForegroundCapture->ShowOnlyComponent(Mesh);
    CaptureOnlyMeshes.AddUnique(Mesh);
}

void ALGForegroundCompositor::UnregisterDynamicMesh(UMeshComponent* Mesh)
{
    if (ForegroundCapture && Mesh)
    {
        ForegroundCapture->RemoveShowOnlyComponent(Mesh);
        CaptureOnlyMeshes.Remove(Mesh);
    }
}

void ALGForegroundCompositor::ConfigureForegroundObjects()
{
    if (!ForegroundCapture)
    {
        return;
    }

    ForegroundCapture->ClearShowOnlyComponents();
    CaptureOnlyMeshes.Reset();

    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor)
        {
            continue;
        }

        const bool bActorTagged = Actor->ActorHasTag(ObstacleTag);

        TArray<UMeshComponent*> Meshes;
        Actor->GetComponents<UMeshComponent>(Meshes);

        for (UMeshComponent* Mesh : Meshes)
        {
            if (!Mesh)
            {
                continue;
            }

            const bool bComponentTagged = Mesh->ComponentHasTag(ObstacleTag);
            if (!bActorTagged && !bComponentTagged)
            {
                continue;
            }

            Mesh->SetVisibleInSceneCaptureOnly(true);

            Mesh->SetLightingChannels(false, false, true);

            ForegroundCapture->ShowOnlyComponent(Mesh);
            CaptureOnlyMeshes.Add(Mesh);
        }
    }
}

void ALGForegroundCompositor::UpdateCaptureFromCamera()
{
    if (!PlayerCamera.IsValid() || !ForegroundCapture)
    {
        return;
    }

    ForegroundCapture->FOVAngle = PlayerCamera->FieldOfView;
    ForegroundCapture->ProjectionType = PlayerCamera->ProjectionMode;
    ForegroundCapture->OrthoWidth = PlayerCamera->OrthoWidth;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;

    if (!LocalPlayer || !LocalPlayer->ViewportClient || !PC->PlayerCameraManager)
    {
        return;
    }

    FSceneViewProjectionData Projection;
    if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, Projection))
    {
        return;
    }

    ForegroundCapture->SetWorldLocationAndRotation(
        Projection.ViewOrigin,
        PC->PlayerCameraManager->GetCameraRotation());

    ForegroundCapture->bUseCustomProjectionMatrix = true;
    ForegroundCapture->CustomProjectionMatrix = Projection.ProjectionMatrix;

    if (ForegroundFillLight)
    {
        ForegroundFillLight->SetWorldLocation(Projection.ViewOrigin);
    }

    const FIntPoint ViewSize = Projection.GetConstrainedViewRect().Size();
    if (ViewSize.X <= 0 || ViewSize.Y <= 0 || !ForegroundRenderTarget)
    {
        return;
    }

    const float Scale = FMath::Min(
        1.0f,
        FMath::Min(
            float(FMath::Max(256, RenderTargetWidth)) / ViewSize.X,
            float(FMath::Max(256, RenderTargetHeight)) / ViewSize.Y));

    const int32 Width = FMath::Max(1, FMath::RoundToInt(ViewSize.X * Scale));
    const int32 Height = FMath::Max(1, FMath::RoundToInt(ViewSize.Y * Scale));

    if (ForegroundRenderTarget->SizeX != Width ||
        ForegroundRenderTarget->SizeY != Height)
    {
        ForegroundRenderTarget->ResizeTarget(Width, Height);
    }
}

bool ALGForegroundCompositor::ProjectWorldToViewportUV(
    APlayerController* PlayerController,
    const FVector& WorldLocation,
    const FIntPoint& ViewSize,
    FVector2D& OutUV) const
{
    if (!PlayerController || ViewSize.X <= 0 || ViewSize.Y <= 0)
    {
        return false;
    }

    FVector2D ScreenPosition;
    if (!PlayerController->ProjectWorldLocationToScreen(
            WorldLocation,
            ScreenPosition,
            true))
    {
        return false;
    }

    OutUV.X = ScreenPosition.X / float(ViewSize.X);
    OutUV.Y = ScreenPosition.Y / float(ViewSize.Y);
    return true;
}

void ALGForegroundCompositor::UpdateScreenSpaceBeam()
{
    if (!CompositeMID || !PlayerSpotLight.IsValid())
    {
        return;
    }

    if (bUsesRevealDepth)
    {
        CompositeMID->SetScalarParameterValue(TEXT("RevealOcclusionEnabled"), bSceneOcclusionEnabled ? 1.f : 0.f);
        if (OcclusionSceneDepth)
            CompositeMID->SetTextureParameterValue(TEXT("RevealSceneDepth"), OcclusionSceneDepth);
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;

    if (!PC || !LocalPlayer || !LocalPlayer->ViewportClient)
    {
        CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.0f);
        return;
    }

    FSceneViewProjectionData Projection;
    if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, Projection))
    {
        CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.0f);
        return;
    }

    const FIntPoint ViewSize = Projection.GetConstrainedViewRect().Size();
    if (ViewSize.X <= 0 || ViewSize.Y <= 0)
    {
        CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.0f);
        return;
    }

    USpotLightComponent* SpotLight = PlayerSpotLight.Get();
    if (!SpotLight || !SpotLight->IsVisible())
    {
        CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.0f);
        return;
    }

    const FVector Origin = SpotLight->GetComponentLocation();
    const FVector Forward = SpotLight->GetForwardVector();
    const FVector Up = SpotLight->GetUpVector();

    const float Distance = FMath::Max(1.0f, SpotLight->AttenuationRadius);
    const float OuterAngle = FMath::Clamp(
        SpotLight->OuterConeAngle,
        0.1f,
        85.0f);

    const float HalfWidth =
        FMath::Tan(FMath::DegreesToRadians(OuterAngle)) *
        Distance *
        FMath::Max(0.1f, BeamScreenWidthScale);

    const FVector EndCenter = Origin + Forward * Distance;
    const FVector EndTop = EndCenter + Up * HalfWidth;
    const FVector EndBottom = EndCenter - Up * HalfWidth;

    FVector2D P0 = FVector2D::ZeroVector;
    FVector2D P1 = FVector2D::ZeroVector;
    FVector2D P2 = FVector2D::ZeroVector;

    const bool bProjected =
        ProjectWorldToViewportUV(PC, Origin, ViewSize, P0) &&
        ProjectWorldToViewportUV(PC, EndTop, ViewSize, P1) &&
        ProjectWorldToViewportUV(PC, EndBottom, ViewSize, P2);

    if (!bProjected)
    {
        CompositeMID->SetScalarParameterValue(TEXT("BeamEnabled"), 0.0f);
        return;
    }

    CompositeMID->SetVectorParameterValue(
        TEXT("BeamP0"),
        FLinearColor(P0.X, P0.Y, 0.0f, 0.0f));

    CompositeMID->SetVectorParameterValue(
        TEXT("BeamP1"),
        FLinearColor(P1.X, P1.Y, 0.0f, 0.0f));

    CompositeMID->SetVectorParameterValue(
        TEXT("BeamP2"),
        FLinearColor(P2.X, P2.Y, 0.0f, 0.0f));

    CompositeMID->SetScalarParameterValue(
        TEXT("BeamFeather"),
        FMath::Max(0.0f, BeamScreenFeather));

    CompositeMID->SetScalarParameterValue(
        TEXT("BeamEnabled"),
        1.0f);
}
