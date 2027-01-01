#include "LGSpaceLightPawn.h"

#include "LGTitleFlow.h"
#include "LGBeamOcclusionComponent.h"
#include "WaterBodyActor.h"
#include "WaterBodyComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASpaceLightPawn::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ApplyLightAppearance();
}

void ASpaceLightPawn::ApplyLightAppearance()
{
    const float Distance = FMath::Max(100.0f, LightDistance);
    const float OuterAngle = FMath::Clamp(
        LightOuterConeAngle,
        1.0f,
        85.0f
    );
    const float InnerAngle = FMath::Clamp(
        LightInnerConeAngle,
        0.0f,
        OuterAngle
    );

    if (SpotLight)
    {
        UpdateLightDirection();
        SpotLight->SetIntensity(FMath::Max(0.0f, LightIntensity));
        SpotLight->SetAttenuationRadius(Distance);
        SpotLight->SetInnerConeAngle(InnerAngle);
        SpotLight->SetOuterConeAngle(OuterAngle);
    }

    UpdateBeamMesh(OuterAngle);
}

void ASpaceLightPawn::UpdateBeamMesh(float OuterConeAngle)
{
    if (!BeamMesh)
    {
        return;
    }

    const float Distance = FMath::Max(100.0f, LightDistance);
    const float SafeOuterAngle = FMath::Clamp(
        OuterConeAngle,
        1.0f,
        85.0f
    );

    constexpr float ConeHeight = 100.0f;
    constexpr float ConeRadius = 50.0f;

    const float BeamRadius =
        FMath::Tan(FMath::DegreesToRadians(SafeOuterAngle)) *
        Distance;

    const float LengthScale =
        Distance / ConeHeight;

    const float RadiusScale =
        BeamRadius / ConeRadius;

    BeamMesh->SetRelativeLocation(
        FVector(Distance * 0.5f, 0.0f, 0.0f)
    );

    BeamMesh->SetRelativeRotation(
        FRotator(90.0f, 0.0f, 0.0f)
    );

    BeamMesh->SetRelativeScale3D(
        FVector(
            RadiusScale,
            RadiusScale * FMath::Clamp(BeamDepthScale, 0.001f, 1.0f),
            LengthScale
        )
    );
}

void ASpaceLightPawn::UpdateUnderwaterBeam(float DeltaTime)
{
    if (!BeamMID || !SpotLight)
    {
        return;
    }

    if (!CachedWaterBody.IsValid() && GetWorld())
    {
        for (TActorIterator<AWaterBody> It(GetWorld()); It; ++It)
        {
            CachedWaterBody = *It;
            break;
        }
    }

    const float DogTopZ = Capsule ? Capsule->Bounds.GetBox().Max.Z : GetActorLocation().Z;
    FVector SurfaceLocation = FVector::ZeroVector;
    FVector SurfaceNormal = FVector::UpVector;
    FVector WaterVelocity = FVector::ZeroVector;
    float WaterDepth = 0.0f;
    bool bHasSurfaceInfo = false;

    if (AWaterBody* WaterBody = CachedWaterBody.Get())
    {
        if (UWaterBodyComponent* WaterComponent = WaterBody->GetWaterBodyComponent())
        {
            WaterComponent->GetWaterSurfaceInfoAtLocation(
                GetActorLocation(), SurfaceLocation, SurfaceNormal,
                WaterVelocity, WaterDepth, false);
            bHasSurfaceInfo = FMath::IsFinite(SurfaceLocation.Z);
        }
    }

    const bool bUnderwater = bHasSurfaceInfo && DogTopZ < SurfaceLocation.Z;
    bDogUnderwater = bUnderwater;


    const float TargetOpacity = FMath::Clamp(
        bUnderwater ? UnderwaterBeamOpacity : BeamOpacity, 0.0f, 1.0f);
    const FLinearColor TargetColor = bUnderwater ? UnderwaterBeamColor : BeamColor;
    const float TargetEmissiveStrength = FMath::Max(0.0f,
        bUnderwater ? UnderwaterBeamEmissiveStrength : BeamEmissiveStrength);

    if (DeltaTime <= 0.0f || UnderwaterBeamBlendSpeed <= 0.0f)
    {
        CurrentBeamOpacity = TargetOpacity;
        CurrentBeamColor = TargetColor;
        CurrentBeamEmissiveStrength = TargetEmissiveStrength;
    }
    else
    {
        CurrentBeamOpacity = FMath::FInterpTo(
            CurrentBeamOpacity, TargetOpacity, DeltaTime, UnderwaterBeamBlendSpeed);
        CurrentBeamColor = FMath::CInterpTo(
            CurrentBeamColor, TargetColor, DeltaTime, UnderwaterBeamBlendSpeed);
        CurrentBeamEmissiveStrength = FMath::FInterpTo(
            CurrentBeamEmissiveStrength, TargetEmissiveStrength,
            DeltaTime, UnderwaterBeamBlendSpeed);
    }

    BeamMID->SetScalarParameterValue(TEXT("BeamBaseOpacity"), CurrentBeamOpacity);
    BeamMID->SetVectorParameterValue(TEXT("BeamColor"), CurrentBeamColor);
    BeamMID->SetScalarParameterValue(TEXT("BeamEmissiveStrength"), CurrentBeamEmissiveStrength);

}

void ASpaceLightPawn::UpdateLightFromEnergy()
{
    if (!SpotLight)
    {
        return;
    }

    const float SafeMaxEnergy = FMath::Max(1.0f, MaxLightEnergy);
    const float EnergyPercent = FMath::Clamp(
        CurrentLightEnergy / SafeMaxEnergy,
        0.0f,
        1.0f
    );

    const float MaxOuterAngle = FMath::Clamp(
        LightOuterConeAngle,
        1.0f,
        85.0f
    );

    const float MinOuterAngle = FMath::Clamp(
        MinLightOuterConeAngle,
        1.0f,
        MaxOuterAngle
    );

    const float CurrentOuterAngle = FMath::Lerp(
        MinOuterAngle,
        MaxOuterAngle,
        EnergyPercent
    );

    const float MaxInnerAngle = FMath::Clamp(
        LightInnerConeAngle,
        0.0f,
        MaxOuterAngle
    );

    const float InnerRatio = MaxOuterAngle > 0.0f
        ? MaxInnerAngle / MaxOuterAngle
        : 0.0f;

    const float CurrentInnerAngle = FMath::Clamp(
        CurrentOuterAngle * InnerRatio,
        0.0f,
        CurrentOuterAngle
    );

    SpotLight->SetInnerConeAngle(CurrentInnerAngle);
    SpotLight->SetOuterConeAngle(CurrentOuterAngle);

    UpdateBeamMesh(CurrentOuterAngle);
}

void ASpaceLightPawn::AddLightEnergy(float Amount)
{
    const float SafeMaxEnergy = FMath::Max(1.0f, MaxLightEnergy);

    CurrentLightEnergy = FMath::Clamp(
        CurrentLightEnergy + Amount,
        0.0f,
        SafeMaxEnergy
    );

    UpdateLightFromEnergy();
}

bool ASpaceLightPawn::IsLocationInsideCurrentLight(
    const FVector& WorldLocation) const
{
    if (!SpotLight || !SpotLight->IsVisible())
    {
        return false;
    }

    if (TitleFlow && TitleFlow->IsBlockingLight())
    {
        return false;
    }

    const FVector LightPosition = SpotLight->GetComponentLocation();
    const FVector ToLocation = WorldLocation - LightPosition;
    const float Distance = ToLocation.Size();

    if (Distance > SpotLight->AttenuationRadius)
    {
        return false;
    }

    if (Distance <= KINDA_SMALL_NUMBER)
    {
        return true;
    }

    const FVector DirectionToLocation = ToLocation / Distance;
    const float DirectionDot = FVector::DotProduct(
        SpotLight->GetForwardVector(),
        DirectionToLocation
    );

    const float ConeLimit = FMath::Cos(
        FMath::DegreesToRadians(SpotLight->OuterConeAngle)
    );

    return DirectionDot >= ConeLimit;
}

void ASpaceLightPawn::UpdateDogBlink(float DeltaTime)
{
    static const FName BlinkMorph(TEXT("BlinkBoth"));
    constexpr float CloseSeconds = 0.078f;
    constexpr float ClosedSeconds = 0.018f;
    constexpr float OpenSeconds = 0.123f;

    if (!DogMesh || !DogMesh->IsVisible() || bLevelTransitionActive || bEndingSequenceActive)
    {
        if (DogMesh && SecondsUntilDogBlink <= 0.0f)
        {
            DogMesh->SetMorphTarget(BlinkMorph, 0.0f);
            SecondsUntilDogBlink = FMath::FRandRange(1.2f, 1.8f);
        }
        return;
    }

    SecondsUntilDogBlink -= DeltaTime;
    if (SecondsUntilDogBlink > 0.0f) return;

    const USkeletalMesh* Mesh = DogMesh->GetSkeletalMeshAsset();
    if (!Mesh || !Mesh->FindMorphTarget(BlinkMorph))
    {
        SecondsUntilDogBlink = 1.5f;
        return;
    }

    const float Elapsed = -SecondsUntilDogBlink;
    const float ReopenAt = CloseSeconds + ClosedSeconds;
    if (Elapsed >= ReopenAt + OpenSeconds)
    {
        DogMesh->SetMorphTarget(BlinkMorph, 0.0f);
        SecondsUntilDogBlink = FMath::FRandRange(2.6f, 4.8f);
        return;
    }

    const float Close = FMath::SmoothStep(0.0f, CloseSeconds, Elapsed);
    const float Open = FMath::SmoothStep(ReopenAt, ReopenAt + OpenSeconds, Elapsed);
    DogMesh->SetMorphTarget(BlinkMorph, Close * (1.0f - Open));
}

void ASpaceLightPawn::UpdateLightDirection()
{
    if (!SpotLight) return;
    FVector Offset = LightOriginOffset;
    if (ForwardSpeed < 0.0f) Offset.X = -Offset.X;
    SpotLight->SetRelativeLocation(Offset);
    SpotLight->SetRelativeRotation(FRotator(CurrentLightPitch,
        ForwardSpeed < 0.0f ? 180.0f : 0.0f, 0.0f));
}
