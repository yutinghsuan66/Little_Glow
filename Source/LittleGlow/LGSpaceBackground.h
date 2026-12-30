#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGSpaceBackground.generated.h"

class USceneComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class APlayerCameraManager;
class APlayerController;

UCLASS()
class LITTLEGLOW_API ASpaceBackground : public AActor
{
    GENERATED_BODY()

public:
    ASpaceBackground();

    virtual void Tick(float DeltaTime) override;
    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UInstancedStaticMeshComponent> StarField;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars")
    bool ShowStars = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0", ClampMax = "1000"))
    int32 StarCount = 120;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars")
    int32 StarSeed = 7419;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "1000.0", Units = "cm"))
    float StarDistance = 20000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0.1"))
    float StarSpreadMultiplier = 1.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0.0"))
    float StarBrightness = 0.55f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0.0"))
    float TwinkleSpeed = 0.18f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0.02", ClampMax = "1.0"))
    float StarSize = 0.075f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stars",
        meta = (ClampMin = "0.0"))
    float StarParallaxAmount = 0.12f;

private:
    void ResolvePlayerView();
    void RebuildStars();
    void InitializeRuntimeMaterials();
    float GetViewportAspectRatio() const;

    UPROPERTY(Transient)
    TObjectPtr<APlayerCameraManager> CameraManager;

    UPROPERTY(Transient)
    TObjectPtr<APlayerController> PlayerController;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> StarMID;

    TArray<FVector> StarPositions;
    TArray<FTransform> StarTransforms;
    float AppliedBrightness = 0.f;
    float AppliedSpeed = 0.f;
    bool bStarParametersReady = false;

    FVector InitialCameraLocation = FVector::ZeroVector;
    FRotator InitialCameraRotation = FRotator::ZeroRotator;

    bool bViewInitialized = false;
};
