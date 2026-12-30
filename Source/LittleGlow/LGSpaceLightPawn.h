#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "LGSpaceLightPawn.generated.h"

class ALGCameraDistanceTrigger;
class ALGEnvironmentManager;
class UCapsuleComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class USpotLightComponent;
class UPointLightComponent;
class UInputAction;
class UInputMappingContext;
class UPrimitiveComponent;
class AActor;
class UCosmosTitleFlow;
class UMaterialParameterCollection;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class AWaterBody;
class USoundBase;
class UAudioComponent;

UCLASS()
class LITTLEGLOW_API ASpaceLightPawn : public APawn
{
    GENERATED_BODY()

public:
    bool IsBeamOcclusionEnabled() const { return bEnableBeamOcclusion; }
    ASpaceLightPawn();

    void RefreshCompositionAspectRatio();

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UFUNCTION()
    void HandleCollision(
        UPrimitiveComponent* HitComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        FVector NormalImpulse,
        const FHitResult& Hit
    );

    void TriggerFailure();
    bool IsFadingToCheckpoint() const { return bFailureInProgress && !bWaitingForRespawnInput; }

    UFUNCTION(BlueprintCallable, Category = "Audio|Area")
    void SetAreaBackgroundSound(USoundBase* NewSound);

    void BeginLevelTransition();
    bool IsLevelTransitionActive() const { return bLevelTransitionActive; }
    bool BeginEndingSequence();
    void HideLightForEnding();
    bool IsEndingSequenceActive() const { return bEndingSequenceActive; }

    UFUNCTION(BlueprintCallable, Category = "Water Contact")
    bool SetWaterContactAllowed(bool bAllowed);

    UFUNCTION(BlueprintPure, Category = "Water Contact")
    bool IsWaterContactAllowed() const { return bWaterContactAllowed; }

    UFUNCTION(BlueprintCallable, Category = "Water Contact")
    void RegisterWaterSurfaceActor(AActor* WaterActor);


    UFUNCTION(BlueprintCallable, Category = "Checkpoint")
    void SetCheckpointTransform(const FTransform& NewCheckpointTransform);
    void SetCameraCheckpoint(ALGCameraDistanceTrigger* Trigger, const FTransform& Spawn,
        float CameraDistance, const FVector& CameraLocation);

    UFUNCTION(BlueprintCallable, Category = "Movement|Auto Descent")
    bool BeginAutoDescent(float Distance, float Duration, bool bStopAtDestination = true, bool bHideLightDuringDescent = true);

    UFUNCTION(BlueprintCallable, Category = "Movement|Auto Descent")
    bool BeginAutoDescentToLocation(const FVector& Destination, float Duration, bool bStopAtDestination = true, bool bHideLightDuringDescent = true);

    UFUNCTION(BlueprintPure, Category = "Movement|Auto Descent")
    bool IsWaitingAfterAutoDescent() const { return bWaitingAfterAutoDescent; }

    UFUNCTION(BlueprintPure, Category = "Movement|Auto Descent")
    bool IsAutoDescending() const { return bAutoDescending; }

    UFUNCTION(BlueprintCallable, Category = "Movement|Auto Descent")
    void SetAutoDescentDogRotation(FRotator RotationOffset, int32 TravelDirection = 0);

    UFUNCTION(BlueprintPure, Category = "Dog Animation")
    bool IsDogPressingDown() const { return bAutoDescending || bIsPressingDown; }

    UFUNCTION(BlueprintPure, Category = "Dog Animation")
    bool IsDogUnderwater() const { return bDogUnderwater; }

    bool IsDogMovementFrozen() const
    {
        return bLevelTransitionActive || bWaitingForLevelStartInput || bEndingSequenceActive || bFailureInProgress || bWaitingForRespawnInput || bWaitingAfterAutoDescent;
    }

    float GetDogBlendDuration(bool bDown) const
    {
        return bDown ? DogPressBlendTime : DogReleaseBlendTime;
    }

    float GetSecondsSincePlayerInput() const;

    UFUNCTION(BlueprintPure, Category = "Light|Energy")
    float GetCurrentLightEnergy() const { return CurrentLightEnergy; }

    UFUNCTION(BlueprintPure, Category = "Light|Energy")
    float GetLightEnergyPercent() const
    {
        return MaxLightEnergy > 0.0f
            ? CurrentLightEnergy / MaxLightEnergy
            : 0.0f;
    }

    UFUNCTION(BlueprintCallable, Category = "Light|Energy")
    void AddLightEnergy(float Amount);

    UFUNCTION(BlueprintPure, Category = "Light|Reveal")
    bool IsLocationInsideCurrentLight(const FVector& WorldLocation) const;

protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Checkpoint",
        meta = (AllowedClasses = "/Script/LittleGlow.LGCameraDistanceTrigger",
            ToolTip = "Select an LGCameraDistanceTrigger. None keeps the placed pawn location."))
    TObjectPtr<ALGCameraDistanceTrigger> StartingCheckpoint;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Checkpoint")
    TObjectPtr<ALGEnvironmentManager> StartingEnvironmentManager;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Checkpoint",
        meta = (ToolTip = "Environment Group Name for the starting checkpoint. None keeps the manager's initial environment."))
    FName StartingEnvironment = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UCapsuleComponent> Capsule;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio|Area")
    TObjectPtr<UAudioComponent> AreaBackgroundAudio;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio|Area")
    TObjectPtr<UAudioComponent> AreaBackgroundAudioSecondary;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Area",
        meta = (ClampMin = "0.0", Units = "s"))
    float BackgroundAudioFadeDuration = 3.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USkeletalMeshComponent> DogMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> SpaceHelmet;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Composition")
    bool bUseFixedComposition = true;

   
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Composition", meta = (ClampMin = "0.5", ClampMax = "4.0"))
    float CompositionAspectRatio = 16.f / 9.f;


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USpotLightComponent> SpotLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BeamMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UPointLightComponent> PlayerFillLight;


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UCosmosTitleFlow> TitleFlow;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> InputMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> PressDownAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> SweepLightAction;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float ForwardSpeed = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float UpwardAcceleration = 120.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float DownwardAcceleration = 350.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float MaxUpwardSpeed = 250.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float MaxDownwardSpeed = 400.0f;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Horizontal Framing")
    bool bAutoCameraHorizontalOffset = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Horizontal Framing",
        meta = (ClampMin = "0.0", Units = "cm", EditCondition = "bAutoCameraHorizontalOffset"))
    float CameraHorizontalOffset = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Horizontal Framing",
        meta = (ClampMin = "0.0", EditCondition = "bAutoCameraHorizontalOffset"))
    float CameraHorizontalFollowSpeed = 4.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Control")
    float LightSweepSpeed = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Control")
    float MinLightPitch = -45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Control")
    float MaxLightPitch = 45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Control")
    FVector LightOriginOffset = FVector(60.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "0.0", Units = "Lumens"))
    float LightIntensity = 10000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "100.0", Units = "cm"))
    float LightDistance = 1500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "0.0", ClampMax = "80.0", Units = "deg"))
    float LightInnerConeAngle = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "1.0", ClampMax = "85.0", Units = "deg"))
    float LightOuterConeAngle = 16.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Energy",
        meta = (ClampMin = "1.0"))
    float MaxLightEnergy = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Energy",
        meta = (ClampMin = "0.0"))
    float LightEnergyDrainPerSecond = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Energy",
        meta = (ClampMin = "1.0", ClampMax = "85.0", Units = "deg"))
    float MinLightOuterConeAngle = 4.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light|Energy")
    float CurrentLightEnergy = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance")
    FLinearColor BeamColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BeamOpacity = 0.22f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "0.001", ClampMax = "1.0", UIMin = "0.001", UIMax = "1.0",
            ToolTip = "Y-axis thickness only. 1 = original; 0.1 = one tenth as thick. Does not change beam length or vertical spread."))
    float BeamDepthScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ToolTip = "Occlude the beam behind solid foreground objects. Water and light orbs retain their original appearance."))
    bool bEnableBeamOcclusion = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Appearance",
        meta = (ClampMin = "0.0"))
    float BeamEmissiveStrength = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Underwater",
        meta = (ClampMin = "0.0"))
    float UnderwaterBeamEmissiveStrength = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Underwater")
    float WaterSurfaceZ = 11646.716f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Underwater",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float UnderwaterBeamOpacity = 0.65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Underwater")
    FLinearColor UnderwaterBeamColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Underwater",
        meta = (ClampMin = "0.0"))
    float UnderwaterBeamBlendSpeed = 8.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Light|Appearance")
    TObjectPtr<UMaterialInterface> BeamMaterial;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Light|Obstacle Reveal")
    TObjectPtr<UMaterialParameterCollection> FlashlightRevealParameters;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dog Animation",
        meta = (ClampMin = "0.01", Units = "s"))
    float DogPressBlendTime = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dog Animation",
        meta = (ClampMin = "0.01", Units = "s"))
    float DogReleaseBlendTime = 0.7f;

private:

    bool IsWaterSurfaceActor(const AActor* Actor) const;
    void IgnoreWaterActorForMovement(AActor* Actor);
    void ClearWaterMovementIgnores();
    void MoveWithWaterContact(const FVector& Destination, FHitResult& OutHit);

    UPROPERTY(Transient, VisibleInstanceOnly, Category = "Water Contact")
    bool bDogUnderwater = false;
    bool bWaterContactAllowed = false;

    TArray<TWeakObjectPtr<AActor>> RegisteredWaterSurfaces;
    TArray<TWeakObjectPtr<AActor>> WaterMovementIgnores;

    void UpdateDogBlink(float DeltaTime);
    float SecondsUntilDogBlink = 0.0f;

    void UpdateAutoDescent(float DeltaTime);
    void FinishAutoDescent();
    void RestoreAutoDescentLight();

    bool bAutoDescending = false;
    bool bWaitingAfterAutoDescent = false;
    bool bAutoDescentStopAtDestination = true;
    bool bAutoDescentLightHidden = false;
    bool bAutoDescentSpotWasVisible = false;
    bool bAutoDescentBeamWasVisible = false;
    bool bRotateDogDuringDescent = false;
    FQuat InitialDogRotation = FQuat::Identity;
    int32 InitialDogTravelDirection = 1;
    FQuat AutoDescentDogStart = FQuat::Identity;
    FQuat AutoDescentDogEnd = FQuat::Identity;
    FRotator CheckpointDogRotation = FRotator::ZeroRotator;
    float CheckpointForwardSpeed = 300.0f;
    int32 AutoDescentTravelDirection = 0;
    FVector AutoDescentStart = FVector::ZeroVector;
    FVector AutoDescentEnd = FVector::ZeroVector;
    float AutoDescentDuration = 1.0f;
    float AutoDescentElapsed = 0.0f;

    void UpdateLightDirection();
    void ApplyLightAppearance();
    void UpdateLightFromEnergy();
    void UpdateBeamMesh(float OuterConeAngle);
    void UpdateUnderwaterBeam(float DeltaTime);
    void UpdateCameraHorizontalOffset(float DeltaTime);
    void StartPressDown();
    void StopPressDown();
    void PausePressed();
    void SweepLight(const FInputActionValue& Value);

    bool bIsPressingDown = false;
    float VerticalVelocity = 0.0f;
    float CurrentLightPitch = 0.0f;
    float SecondsSincePlayerInput = 0.0f;

    void RestoreCheckpointCamera();
    TWeakObjectPtr<ALGCameraDistanceTrigger> CheckpointCameraTrigger;
    float CheckpointCameraDistance = 1000.f;
    FVector CheckpointCameraLocation = FVector::ZeroVector;
    FTransform CheckpointTransform;
    FName CheckpointEnvironment = NAME_None;
    TWeakObjectPtr<ALGEnvironmentManager> CheckpointEnvironmentManager;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void UpdateFailureFade(float DeltaTime);
    void ResetAtCheckpoint();
    void RemoveFailureCover();
    float FailureTime = 0.f;
    TSharedPtr<class SWidget> FailureCover;
    TWeakObjectPtr<class UGameViewportClient> FailureViewport;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BeamMID;
    TWeakObjectPtr<AWaterBody> CachedWaterBody;
    float BaseCameraSocketOffsetY = 0.0f;
    float CurrentBeamOpacity = 0.22f;
    float CurrentBeamEmissiveStrength = 1.0f;
    FLinearColor CurrentBeamColor = FLinearColor::White;
    UPROPERTY(Transient)
    TObjectPtr<USoundBase> CurrentAreaBackgroundSound;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> ActiveAreaBackgroundAudio;

    bool bLevelTransitionActive = false;
    bool bWaitingForLevelStartInput = false;
    bool bLevelStartInputArmed = false;
    float LevelStartInputReadyTime = 0.f;
    bool bEndingSequenceActive = false;
    bool bFailureInProgress = false;
    bool bWaitingForRespawnInput = false;
};



