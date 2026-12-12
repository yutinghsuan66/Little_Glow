#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGForegroundCompositor.generated.h"

class USceneComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UCameraComponent;
class UMeshComponent;
class USpotLightComponent;
class UPointLightComponent;

UCLASS()
class LITTLEGLOW_API ALGForegroundCompositor : public AActor
{
    GENERATED_BODY()

public:
    ALGForegroundCompositor();

    virtual void Tick(float DeltaTime) override;
    void RegisterDynamicMesh(UMeshComponent* Mesh);
    void UnregisterDynamicMesh(UMeshComponent* Mesh);
    bool IsReadyForDisplay() const { return bInitialized; }
    void SetSceneOcclusion(UTextureRenderTarget2D* SceneDepth, bool bEnabled);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneCaptureComponent2D> ForegroundCapture;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UPointLightComponent> ForegroundFillLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composite",
        meta = (ClampMin = "256"))
    int32 RenderTargetWidth = 1920;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composite",
        meta = (ClampMin = "256"))
    int32 RenderTargetHeight = 1080;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Composite")
    TObjectPtr<UMaterialInterface> CompositeMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foreground")
    FName ObstacleTag = TEXT("FlashlightObstacle");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam 2D",
        meta = (ClampMin = "0.1", ClampMax = "3.0"))
    float BeamScreenWidthScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam 2D",
        meta = (ClampMin = "0.0", ClampMax = "0.1"))
    float BeamScreenFeather = 0.006f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foreground Appearance",
        meta = (ClampMin = "0.0"))
    float ForegroundFillIntensity = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foreground Appearance",
        meta = (ClampMin = "100.0"))
    float ForegroundFillRadius = 50000.0f;

private:
    void TryInitialize();
    void ConfigureForegroundObjects();
    void UpdateCaptureFromCamera();
    void UpdateScreenSpaceBeam();

    bool ProjectWorldToViewportUV(
        APlayerController* PlayerController,
        const FVector& WorldLocation,
        const FIntPoint& ViewSize,
        FVector2D& OutUV) const;

    UPROPERTY(Transient)
    TObjectPtr<UTextureRenderTarget2D> ForegroundRenderTarget;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CompositeMID;

    TWeakObjectPtr<UCameraComponent> PlayerCamera;
    TWeakObjectPtr<USpotLightComponent> PlayerSpotLight;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMeshComponent>> CaptureOnlyMeshes;

    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> OcclusionSceneDepth;
    bool bSceneOcclusionEnabled = false;
    bool bUsesRevealDepth = false;
    bool bInitialized = false;
};
