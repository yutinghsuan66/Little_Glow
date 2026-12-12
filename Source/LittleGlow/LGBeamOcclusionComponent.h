#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LGBeamOcclusionComponent.generated.h"
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS(ClassGroup=(Cosmos), meta=(BlueprintSpawnableComponent))
class LITTLEGLOW_API ULGBeamOcclusionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    ULGBeamOcclusionComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beam Occlusion", meta=(ClampMin="256",ClampMax="3840"))
    int32 MaxCaptureWidth = 1920;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beam Occlusion", meta=(ClampMin="0.0",Units="cm"))
    float DepthBias = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beam Occlusion", meta=(ClampMin="0.01",Units="cm"))
    float EdgeSoftness = 2.f;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void UpdateOrbOcclusion(bool bEnabled);
    UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> DepthCapture;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> DepthTarget;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BeamMID;
};


