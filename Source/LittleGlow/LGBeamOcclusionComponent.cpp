#include "LGBeamOcclusionComponent.h"
#include "Misc/ScopeExit.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SceneView.h"
#include "WaterBodyActor.h"
#include "WaterZoneActor.h"
#include "LGLightOrb.h"
#include "LGForegroundCompositor.h"
#include "LGSpaceLightPawn.h"

ULGBeamOcclusionComponent::ULGBeamOcclusionComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}
namespace
{
void BindSceneDepth(UMaterialInstanceDynamic& Material, FName Name, UTexture* Depth)
{
    UTexture* Existing = nullptr;
    if (!Material.GetTextureParameterValue(FMaterialParameterInfo(Name), Existing) || Existing != Depth)
        Material.SetTextureParameterValue(Name, Depth);
}
}

void ULGBeamOcclusionComponent::UpdateOrbOcclusion(bool bEnabled)
{
    for (TActorIterator<ALGLightOrb> It(GetWorld()); It; ++It)
    {
        TArray<UStaticMeshComponent*> Meshes;
        It->GetComponents(Meshes);
        for (UStaticMeshComponent* Mesh : Meshes)
        {
            for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
            {
                UMaterialInterface* Material = Mesh->GetMaterial(Slot);
                float Supported = 0.f;
                if (!Material || !Material->GetScalarParameterValue(
                    FMaterialParameterInfo(TEXT("OrbOcclusionEnabled")), Supported)) continue;
                UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
                if (!MID) MID = Mesh->CreateDynamicMaterialInstance(Slot);
                if (!MID) continue;
                const float Desired = bEnabled ? 1.f : 0.f;
                if (Supported != Desired)
                    MID->SetScalarParameterValue(TEXT("OrbOcclusionEnabled"), Desired);
                if (bEnabled && DepthTarget)
                    BindSceneDepth(*MID, TEXT("OrbSceneDepthTexture"), DepthTarget.Get());
            }
        }
    }
}

void ULGBeamOcclusionComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime,TickType,TickFunction);
    if (!BeamMID)
    {
        TArray<UStaticMeshComponent*> Meshes;
        GetOwner()->GetComponents(Meshes);
        for (auto* Mesh:Meshes)
            if (Mesh && Mesh->GetFName()==TEXT("BeamMesh"))
                BeamMID=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    }
    bool bCaptured = false;
    ON_SCOPE_EXIT
    {
        UpdateOrbOcclusion(bCaptured);
        for (TActorIterator<ALGForegroundCompositor> It(GetWorld()); It; ++It)
            It->SetSceneOcclusion(bCaptured ? DepthTarget.Get() : nullptr, bCaptured);
    };
    if (!BeamMID) return;
    
    float SupportsOcclusion=0.f;
    if (!BeamMID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("BeamOcclusionEnabled")),SupportsOcclusion)) return;
    ON_SCOPE_EXIT
    {
        if (!bCaptured && BeamMID)
            BeamMID->SetScalarParameterValue(TEXT("BeamOcclusionEnabled"),0.f);
    };
    const ASpaceLightPawn* Dog=Cast<ASpaceLightPawn>(GetOwner());
    if (!Dog || !Dog->IsBeamOcclusionEnabled()) return;
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    auto* LP=PC ? PC->GetLocalPlayer() : nullptr;
    if (!LP || !LP->ViewportClient || !PC->PlayerCameraManager) return;
    FSceneViewProjectionData Projection;
    if (!LP->GetProjectionData(LP->ViewportClient->Viewport,Projection)) return;
    const FIntPoint ViewSize=Projection.GetConstrainedViewRect().Size();
    if (ViewSize.X<=0 || ViewSize.Y<=0) return;
    const float Ratio=FMath::Min(1.f,float(FMath::Clamp(MaxCaptureWidth,256,3840))/ViewSize.X);
    const int32 Width=FMath::Max(1,FMath::RoundToInt(ViewSize.X*Ratio));
    const int32 Height=FMath::Max(1,FMath::RoundToInt(ViewSize.Y*Ratio));
    if (!DepthCapture)
    {
        DepthTarget=NewObject<UTextureRenderTarget2D>(this,TEXT("BeamSceneDepthTarget"));
        DepthTarget->ClearColor=FLinearColor(100000000.f,0,0,0);
        DepthTarget->InitCustomFormat(Width,Height,PF_R32_FLOAT,false);
        DepthTarget->UpdateResourceImmediate(true);
        DepthCapture=NewObject<USceneCaptureComponent2D>(GetOwner(),TEXT("BeamSceneDepthCapture"));
        DepthCapture->CaptureSource=SCS_SceneDepth;
        DepthCapture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
        DepthCapture->bCaptureEveryFrame=false;
        DepthCapture->bCaptureOnMovement=false;
        DepthCapture->TextureTarget=DepthTarget;
        DepthCapture->ShowFlags.SetTranslucency(false);
        DepthCapture->ShowFlags.SetFog(false);
        DepthCapture->ShowFlags.SetVolumetricFog(false);
        DepthCapture->ShowFlags.SetAtmosphere(false);
        DepthCapture->ShowFlags.SetLighting(false);
        DepthCapture->RegisterComponent();
        DepthCapture->HiddenActors.Add(GetOwner());
        
        for (TActorIterator<ALGForegroundCompositor> It(GetWorld()); It; ++It)
            It->AddTickPrerequisiteComponent(this);
        
        for (TActorIterator<AActor> It(GetWorld());It;++It)
            if (It->IsA<AWaterBody>() || It->IsA<AWaterZone>() || It->IsA<ALGLightOrb>())
                DepthCapture->HiddenActors.Add(*It);
        
        const FName RevealTag(TEXT("FlashlightObstacle"));
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            TArray<UMeshComponent*> Meshes;
            It->GetComponents<UMeshComponent>(Meshes);
            const bool bActorTagged = It->ActorHasTag(RevealTag);
            for (UMeshComponent* Mesh : Meshes)
                if (Mesh && (bActorTagged || Mesh->ComponentHasTag(RevealTag)))
                    DepthCapture->HideComponent(Mesh);
        }
    }
    if (DepthTarget->SizeX!=Width || DepthTarget->SizeY!=Height) DepthTarget->ResizeTarget(Width,Height);
    DepthCapture->SetWorldLocationAndRotation(Projection.ViewOrigin,PC->PlayerCameraManager->GetCameraRotation());
    DepthCapture->bUseCustomProjectionMatrix=true;
    DepthCapture->CustomProjectionMatrix=Projection.ProjectionMatrix;
    DepthCapture->CaptureScene();
    bCaptured = true;
    BindSceneDepth(*BeamMID, TEXT("BeamSceneDepthTexture"), DepthTarget.Get());
    BeamMID->SetScalarParameterValue(TEXT("BeamOcclusionBias"),FMath::Max(0.f,DepthBias));
    BeamMID->SetScalarParameterValue(TEXT("BeamOcclusionSoftness"),FMath::Max(.01f,EdgeSoftness));
    BeamMID->SetScalarParameterValue(TEXT("BeamOcclusionEnabled"),1.f);
}
void ULGBeamOcclusionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    UpdateOrbOcclusion(false);
    if (BeamMID) BeamMID->SetScalarParameterValue(TEXT("BeamOcclusionEnabled"),0.f);
    if (DepthCapture) DepthCapture->DestroyComponent();
    DepthCapture=nullptr;DepthTarget=nullptr;BeamMID=nullptr;
    Super::EndPlay(Reason);
}




