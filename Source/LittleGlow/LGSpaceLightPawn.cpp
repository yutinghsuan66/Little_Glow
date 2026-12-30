#include "LGSpaceLightPawn.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"

#include "LGTitleFlow.h"
#include "LGVideoSettings.h"
#include "LGLevelEntranceFade.h"
#include "LGBeamOcclusionComponent.h"
#include "LGEnvironmentManager.h"
#include "LGDoubleSlidingDoorTrigger.h"
#include "LGLightOrb.h"
#include "LGMovingAnimatedObstacle.h"
#include "LGMovingObstacleTrigger.h"
#include "LGChasingAnimatedObstacle.h"
#include "LGChasingObstacleTrigger.h"
#include "LGAutoDescendTrigger.h"
#include "LGCameraDistanceTrigger.h"
#include "LGWaterContactTrigger.h"
#include "WaterBodyActor.h"
#include "WaterBodyComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASpaceLightPawn::ASpaceLightPawn()
{
    PrimaryActorTick.bCanEverTick = true;

    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    RootComponent = Capsule;
    Capsule->InitCapsuleSize(35.0f, 35.0f);
    Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Capsule->SetCollisionResponseToAllChannels(ECR_Block);
    Capsule->SetGenerateOverlapEvents(true);

    AreaBackgroundAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("AreaBackgroundAudio"));
    AreaBackgroundAudio->SetupAttachment(Capsule);
    AreaBackgroundAudio->bAutoActivate = false;
    AreaBackgroundAudio->bIsUISound = true;
    AreaBackgroundAudio->bAllowSpatialization = false;

    AreaBackgroundAudioSecondary = CreateDefaultSubobject<UAudioComponent>(TEXT("AreaBackgroundAudioSecondary"));
    AreaBackgroundAudioSecondary->SetupAttachment(Capsule);
    AreaBackgroundAudioSecondary->bAutoActivate = false;
    AreaBackgroundAudioSecondary->bIsUISound = true;
    AreaBackgroundAudioSecondary->bAllowSpatialization = false;

    DogMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DogMesh"));
    DogMesh->SetupAttachment(Capsule);
    DogMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DogMesh->SetGenerateOverlapEvents(false);
    DogMesh->SetLightingChannels(true, true, false);
    DogMesh->VisibilityBasedAnimTickOption =
        EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    SpaceHelmet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpaceHelmet"));
    SpaceHelmet->SetupAttachment(DogMesh, TEXT("head"));
    SpaceHelmet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpaceHelmet->SetGenerateOverlapEvents(false);
    SpaceHelmet->SetCastShadow(false);
    SpaceHelmet->SetAbsolute(false, false, true);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(Capsule);
    CameraBoom->TargetArmLength = 1000.0f;
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

    SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
    SpotLight->SetupAttachment(Capsule);
    SpotLight->SetRelativeLocation(LightOriginOffset);
    SpotLight->SetRelativeRotation(FRotator::ZeroRotator);
    SpotLight->Intensity = 10000.0f;
    SpotLight->AttenuationRadius = 1500.0f;
    SpotLight->InnerConeAngle = 5.0f;
    SpotLight->OuterConeAngle = 16.0f;
    SpotLight->SetCastShadows(true);
    SpotLight->bUseInverseSquaredFalloff = true;
    SpotLight->SourceRadius = 2.0f;
    SpotLight->SoftSourceRadius = 2.0f;
    SpotLight->ShadowBias = 0.35f;
    SpotLight->ShadowSlopeBias = 0.5f;
    SpotLight->ContactShadowLength = 0.15f;

    BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
    BeamMesh->SetupAttachment(SpotLight);
    BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BeamMesh->SetGenerateOverlapEvents(false);
    BeamMesh->SetCastShadow(false);
    BeamMesh->SetReceivesDecals(false);
    BeamMesh->SetTranslucentSortPriority(-10);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BeamShape(
        TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamLook(
        TEXT("/Game/Materials/MI_CleanScanBeam.MI_CleanScanBeam"));
    if (BeamShape.Succeeded()) BeamMesh->SetStaticMesh(BeamShape.Object);
    if (BeamLook.Succeeded())
    {
        BeamMaterial = BeamLook.Object;
        BeamMesh->SetMaterial(0, BeamMaterial);
    }

    PlayerFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PlayerFillLight"));
    PlayerFillLight->SetupAttachment(Capsule);
    PlayerFillLight->SetIntensityUnits(ELightUnits::Lumens);
    PlayerFillLight->SetIntensity(300.0f);
    PlayerFillLight->SetAttenuationRadius(450.0f);
    PlayerFillLight->SetSourceRadius(40.0f);
    PlayerFillLight->SetCastShadows(false);
    PlayerFillLight->SetLightingChannels(false, true, false);

    TitleFlow = CreateDefaultSubobject<UCosmosTitleFlow>(TEXT("TitleFlow"));
    CreateDefaultSubobject<ULGBeamOcclusionComponent>(TEXT("BeamOcclusion"));

    AutoPossessPlayer = EAutoReceiveInput::Player0;
    Capsule->OnComponentHit.AddDynamic(this, &ASpaceLightPawn::HandleCollision);
}

void ASpaceLightPawn::SetAreaBackgroundSound(USoundBase* NewSound)
{
    if (!AreaBackgroundAudio || !AreaBackgroundAudioSecondary ||
        CurrentAreaBackgroundSound == NewSound)
    {
        return;
    }

    const bool bInitialSound = CurrentAreaBackgroundSound == nullptr &&
        ActiveAreaBackgroundAudio == nullptr;
    CurrentAreaBackgroundSound = NewSound;

    UAudioComponent* PreviousAudio = ActiveAreaBackgroundAudio;
    const float FadeDuration = FMath::Max(0.0f, BackgroundAudioFadeDuration);

    if (PreviousAudio && PreviousAudio->IsPlaying())
    {
        if (FadeDuration > KINDA_SMALL_NUMBER)
        {
            PreviousAudio->FadeOut(FadeDuration, 0.0f);
        }
        else
        {
            PreviousAudio->Stop();
        }
    }

    if (!NewSound)
    {
        ActiveAreaBackgroundAudio = nullptr;
        return;
    }

    UAudioComponent* NextAudio = PreviousAudio == AreaBackgroundAudio
        ? AreaBackgroundAudioSecondary.Get()
        : AreaBackgroundAudio.Get();

    NextAudio->Stop();
    NextAudio->SetSound(NewSound);
    ActiveAreaBackgroundAudio = NextAudio;

    if (bInitialSound || FadeDuration <= KINDA_SMALL_NUMBER)
    {
        NextAudio->SetVolumeMultiplier(1.0f);
        NextAudio->Play();
    }
    else
    {
        NextAudio->FadeIn(FadeDuration, 1.0f);
    }
}

float ASpaceLightPawn::GetSecondsSincePlayerInput() const
{
    return ((TitleFlow && TitleFlow->IsBlockingMovement()) ||
        bAutoDescending || bWaitingAfterAutoDescent)
        ? 0.0f
        : SecondsSincePlayerInput;
}

void ASpaceLightPawn::SetCheckpointTransform(
    const FTransform& NewCheckpointTransform)
{
    CheckpointTransform = NewCheckpointTransform;
    CheckpointCameraTrigger.Reset();
    if (CameraBoom) CheckpointCameraDistance = CameraBoom->TargetArmLength;
    if (Camera) CheckpointCameraLocation = Camera->GetRelativeLocation();
    CheckpointForwardSpeed = ForwardSpeed;
    if (DogMesh)
    {
        CheckpointDogRotation = DogMesh->GetRelativeRotation();
    }

    if (ALGEnvironmentManager* EnvironmentManager =
        (CheckpointEnvironmentManager.IsValid()
            ? CheckpointEnvironmentManager.Get()
            : Cast<ALGEnvironmentManager>(UGameplayStatics::GetActorOfClass(
                this, ALGEnvironmentManager::StaticClass()))))
    {
        const FName ActiveEnvironment =
            EnvironmentManager->GetActiveEnvironment();

        if (!ActiveEnvironment.IsNone())
        {
            CheckpointEnvironment = ActiveEnvironment;
        }
    }
}

void ASpaceLightPawn::RefreshCompositionAspectRatio()
{
    if (Camera && bUseFixedComposition)
    {
        CompositionAspectRatio = LGVideoSettings::GetAspectRatio();
        Camera->SetAspectRatio(CompositionAspectRatio);
        Camera->SetConstraintAspectRatio(true);
    }
}

void ASpaceLightPawn::BeginPlay()
{
    CheckpointEnvironmentManager = StartingEnvironmentManager;
    if (IsValid(StartingCheckpoint) && !StartingEnvironment.IsNone())
    {
        ALGEnvironmentManager* Manager = StartingEnvironmentManager;
        if (!Manager)
        {
            Manager = Cast<ALGEnvironmentManager>(UGameplayStatics::GetActorOfClass(
                this, ALGEnvironmentManager::StaticClass()));
        }
        if (Manager)
        {
            CheckpointEnvironmentManager = Manager;
            Manager->SetActiveEnvironment(StartingEnvironment);
        }
    }

    for (TActorIterator<ALGLevelEntranceFade> It(GetWorld()); It; ++It)
    {
        if (It->bWaitForStartInput)
        {
            bWaitingForLevelStartInput = true;
            LevelStartInputReadyTime = FMath::Max(LevelStartInputReadyTime,
                GetWorld()->GetTimeSeconds() + It->GetStartInputDelay());
            bIsPressingDown = false;
            VerticalVelocity = 0.f;
        }
    }

    if (IsValid(StartingCheckpoint))
    {
        SetActorLocation(StartingCheckpoint->GetActorLocation(), false, nullptr,
            ETeleportType::TeleportPhysics);
    }

    Super::BeginPlay();
    SecondsUntilDogBlink = FMath::FRandRange(1.2f, 1.8f);

    if (Camera && bUseFixedComposition)
    {
        CompositionAspectRatio = LGVideoSettings::GetAspectRatio();
        const float Ratio = CompositionAspectRatio;
        const EAspectRatioAxisConstraint Axis = Camera->bOverrideAspectRatioAxisConstraint
            ? Camera->AspectRatioAxisConstraint.GetValue()
            : GetDefault<ULocalPlayer>()->AspectRatioAxisConstraint.GetValue();
        if (!Camera->bConstrainAspectRatio && Axis == AspectRatio_MaintainYFOV)
        {
            const float HalfFOV = FMath::DegreesToRadians(Camera->FieldOfView * .5f);
            Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(
                FMath::Tan(HalfFOV) * (16.f / 9.f) / FMath::Max(.1f, Camera->AspectRatio))));
        }
        Camera->SetAspectRatio(Ratio);
        Camera->SetConstraintAspectRatio(true);
        Camera->bOverrideAspectRatioAxisConstraint = true;
        Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    }

    if (DogMesh)
    {
        InitialDogRotation = DogMesh->GetRelativeRotation().Quaternion();
    }
    InitialDogTravelDirection = ForwardSpeed < 0.0f ? -1 : 1;

    if (CameraBoom)
    {
        BaseCameraSocketOffsetY = CameraBoom->SocketOffset.Y;
        UpdateCameraHorizontalOffset(0.0f);
    }

    CurrentLightEnergy = FMath::Max(1.0f, MaxLightEnergy);
    ApplyLightAppearance();
    UpdateLightFromEnergy();
    CurrentBeamOpacity = FMath::Clamp(BeamOpacity, 0.0f, 1.0f);
    CurrentBeamColor = BeamColor;
    CurrentBeamEmissiveStrength = FMath::Max(0.0f, BeamEmissiveStrength);
    if (BeamMesh && BeamMaterial)
    {
        BeamMID = BeamMesh->CreateDynamicMaterialInstance(0, BeamMaterial);
        if (BeamMID)
        {
            BeamMID->SetVectorParameterValue(TEXT("BeamColor"), CurrentBeamColor);
            BeamMID->SetScalarParameterValue(TEXT("BeamEmissiveStrength"), CurrentBeamEmissiveStrength);
            BeamMID->SetScalarParameterValue(TEXT("BeamBaseOpacity"), CurrentBeamOpacity);
            UpdateUnderwaterBeam(0.0f);
        }
    }

    SetCheckpointTransform(GetActorTransform());
    if (ALGCameraDistanceTrigger* CameraStart = Cast<ALGCameraDistanceTrigger>(StartingCheckpoint))
    {
        CameraStart->ApplyToPawn(this, true, true);
    }


    APlayerController* PlayerController = Cast<APlayerController>(GetController());
    if (!PlayerController)
    {
        return;
    }

    ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
    if (!LocalPlayer)
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
        LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

    if (InputSubsystem && InputMappingContext)
    {
        InputSubsystem->AddMappingContext(InputMappingContext, 0);
    }
}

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

void ASpaceLightPawn::HandleCollision(
    UPrimitiveComponent* HitComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    FVector NormalImpulse,
    const FHitResult& Hit)
{
    if (TitleFlow && TitleFlow->IsBlockingMovement())
    {
        return;
    }

    if (!OtherActor ||
        OtherActor == this ||
        OtherComp == BeamMesh ||
        bFailureInProgress)
    {
        return;
    }

    if (bWaterContactAllowed && IsWaterSurfaceActor(OtherActor))
    {
        IgnoreWaterActorForMovement(OtherActor);
        return;
    }

    TriggerFailure();
}

void ASpaceLightPawn::TriggerFailure()
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bFailureInProgress || bWaitingForRespawnInput)
    {
        return;
    }

    bFailureInProgress = true;
    RestoreAutoDescentLight();
    bAutoDescending = false;
    bWaitingAfterAutoDescent = false;
    VerticalVelocity = 0.0f;

    FailureTime = 0.f;
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        FailureViewport = Viewport;
        FailureCover = SNew(SBorder)
            .Visibility(EVisibility::HitTestInvisible)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor::Black);
        FailureCover->SetRenderOpacity(0.f);
        Viewport->AddViewportWidgetContent(FailureCover.ToSharedRef(), MAX_int32 - 2);
    }
}

void ASpaceLightPawn::RemoveFailureCover()
{
    if (FailureViewport.IsValid() && FailureCover)
        FailureViewport->RemoveViewportWidgetContent(FailureCover.ToSharedRef());
    FailureCover.Reset();
    FailureViewport.Reset();
}

void ASpaceLightPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveFailureCover();
    Super::EndPlay(Reason);
}

void ASpaceLightPawn::UpdateFailureFade(float DeltaTime)
{
    constexpr float FadeOut = 0.35f;
    constexpr float Hold = 0.16f;
    constexpr float FadeIn = 0.55f;
    FailureTime += FMath::Min(DeltaTime, 0.05f);
    if (!bWaitingForRespawnInput)
    {
        const float T = FMath::Min(FailureTime / FadeOut, 1.f);
        if (FailureCover) FailureCover->SetRenderOpacity(FMath::SmoothStep(0.f, 1.f, T));
        if (T >= 1.f)
        {
            FailureTime = 0.f;
            ResetAtCheckpoint();
        }
        return;
    }

    const float T = FMath::Clamp((FailureTime - Hold) / FadeIn, 0.f, 1.f);
    if (FailureCover) FailureCover->SetRenderOpacity(1.f - FMath::SmoothStep(0.f, 1.f, T));
    if (T >= 1.f)
    {
        RemoveFailureCover();
        bFailureInProgress = false;
    }
}

void ASpaceLightPawn::ResetAtCheckpoint()
{
    SetActorTransform(
        CheckpointTransform,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (DogMesh)
    {
        DogMesh->SetRelativeRotation(CheckpointDogRotation);
    }
    ForwardSpeed = CheckpointForwardSpeed;
    UpdateLightDirection();
    VerticalVelocity = 0.0f;
    bIsPressingDown = false;
    bWaterContactAllowed = false;
    ClearWaterMovementIgnores();

    CurrentLightEnergy = FMath::Max(1.0f, MaxLightEnergy);
    UpdateLightFromEnergy();

    for (TActorIterator<ALGLightOrb> It(GetWorld()); It; ++It)
    {
        It->ResetOrb();
    }

    for (TActorIterator<ALGDoubleSlidingDoorTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetDoor();
    }

    for (TActorIterator<ALGMovingAnimatedObstacle> It(GetWorld());
         It;
         ++It)
    {
        It->ResetObstacle();
    }

    for (TActorIterator<ALGMovingObstacleTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetTrigger();
    }

    for (TActorIterator<ALGChasingAnimatedObstacle> It(GetWorld());
         It;
         ++It)
    {
        It->ResetObstacle();
    }

    for (TActorIterator<ALGChasingObstacleTrigger> It(GetWorld());
         It;
         ++It)
    {
        It->ResetTrigger();
    }

    for (TActorIterator<ALGAutoDescendTrigger> It(GetWorld()); It; ++It)
    {
        It->ResetAfterRespawn();
    }

    if (ALGEnvironmentManager* EnvironmentManager =
        (CheckpointEnvironmentManager.IsValid()
            ? CheckpointEnvironmentManager.Get()
            : Cast<ALGEnvironmentManager>(UGameplayStatics::GetActorOfClass(
                this, ALGEnvironmentManager::StaticClass()))))
    {
        if (!CheckpointEnvironment.IsNone())
        {
            EnvironmentManager->SetActiveEnvironment(
                CheckpointEnvironment
            );
        }
        else
        {
            EnvironmentManager->ResetToInitialEnvironment();
        }
    }

    RestoreCheckpointCamera();
    bWaitingForRespawnInput = true;

    for (TActorIterator<ALGWaterContactTrigger> It(GetWorld()); It; ++It)
    {
        It->RefreshForPawn(this);
    }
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

void ASpaceLightPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bFailureInProgress) UpdateFailureFade(DeltaTime);
    UpdateDogBlink(DeltaTime);
    if (bLevelTransitionActive)
    {
        HideLightForEnding();
        return;
    }
    if (bWaitingForLevelStartInput && GetWorld()->GetTimeSeconds() >= LevelStartInputReadyTime)
    {
        if (const APlayerController* PC = Cast<APlayerController>(GetController()))
            if (!PC->IsInputKeyDown(EKeys::SpaceBar)) bLevelStartInputArmed = true;
    }
    UpdateUnderwaterBeam(DeltaTime);
    UpdateCameraHorizontalOffset(DeltaTime);
    if (bLevelTransitionActive || bEndingSequenceActive) return;

    SecondsSincePlayerInput += DeltaTime;

    if (FlashlightRevealParameters && SpotLight)
    {
        const FVector LightPosition = SpotLight->GetComponentLocation();
        const FVector LightDirection = SpotLight->GetForwardVector();

        UKismetMaterialLibrary::SetVectorParameterValue(
            this,
            FlashlightRevealParameters,
            TEXT("LightPosition"),
            FLinearColor(
                LightPosition.X,
                LightPosition.Y,
                LightPosition.Z,
                1.0f
            )
        );

        UKismetMaterialLibrary::SetVectorParameterValue(
            this,
            FlashlightRevealParameters,
            TEXT("LightDirection"),
            FLinearColor(
                LightDirection.X,
                LightDirection.Y,
                LightDirection.Z,
                0.0f
            )
        );

        UKismetMaterialLibrary::SetScalarParameterValue(
            this,
            FlashlightRevealParameters,
            TEXT("LightRange"),
            SpotLight->AttenuationRadius
        );

        UKismetMaterialLibrary::SetScalarParameterValue(
            this,
            FlashlightRevealParameters,
            TEXT("LightConeCos"),
            FMath::Cos(FMath::DegreesToRadians(SpotLight->OuterConeAngle))
        );

        const bool bRevealEnabled =
            !IsFadingToCheckpoint() &&
            SpotLight->IsVisible() &&
            !(TitleFlow && TitleFlow->IsBlockingLight());

        UKismetMaterialLibrary::SetScalarParameterValue(
            this,
            FlashlightRevealParameters,
            TEXT("RevealEnabled"),
            bRevealEnabled ? 1.0f : 0.0f
        );
    }

    if (TitleFlow && TitleFlow->IsBlockingMovement())
    {
        return;
    }

    if (bWaitingForLevelStartInput || bFailureInProgress || bWaitingForRespawnInput || bWaitingAfterAutoDescent)
    {
        return;
    }

    CurrentLightEnergy = FMath::Max(
        0.0f,
        CurrentLightEnergy - LightEnergyDrainPerSecond * DeltaTime
    );
    UpdateLightFromEnergy();

    if (bAutoDescending)
    {
        SecondsSincePlayerInput = 0.0f;
        UpdateAutoDescent(DeltaTime);
        return;
    }

    if (bIsPressingDown)
    {
        VerticalVelocity -= DownwardAcceleration * DeltaTime;
    }
    else
    {
        VerticalVelocity += UpwardAcceleration * DeltaTime;
    }

    VerticalVelocity = FMath::Clamp(
        VerticalVelocity,
        -MaxDownwardSpeed,
        MaxUpwardSpeed
    );

    FVector Movement;
    Movement.X = ForwardSpeed * DeltaTime;
    Movement.Y = 0.0f;
    Movement.Z = VerticalVelocity * DeltaTime;

    FHitResult MovementHit;
    MoveWithWaterContact(GetActorLocation() + Movement, MovementHit);
}

bool ASpaceLightPawn::BeginAutoDescent(float Distance, float Duration,
    bool bStopAtDestination, bool bHideLightDuringDescent)
{
    if (!FMath::IsFinite(Distance) || Distance <= 0.0f)
    {
        return false;
    }
    return BeginAutoDescentToLocation(
        GetActorLocation() - FVector(0.0f, 0.0f, Distance), Duration,
        bStopAtDestination, bHideLightDuringDescent);
}

bool ASpaceLightPawn::BeginAutoDescentToLocation(
    const FVector& Destination, float Duration,
    bool bStopAtDestination, bool bHideLightDuringDescent)
{
    if (bAutoDescending || IsDogMovementFrozen() ||
        (TitleFlow && TitleFlow->IsBlockingMovement()) ||
        Destination.ContainsNaN() || !FMath::IsFinite(Duration) ||
        Destination.Z >= GetActorLocation().Z || Duration <= 0.0f)
    {
        return false;
    }
    AutoDescentStart = GetActorLocation();
    AutoDescentEnd = Destination;
    AutoDescentDuration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
    AutoDescentElapsed = 0.0f;
    bRotateDogDuringDescent = false;
    AutoDescentTravelDirection = 0;
    bAutoDescending = true;
    bAutoDescentStopAtDestination = bStopAtDestination;
    bAutoDescentLightHidden = bHideLightDuringDescent;
    if (bAutoDescentLightHidden)
    {
        bAutoDescentSpotWasVisible = SpotLight && SpotLight->IsVisible();
        bAutoDescentBeamWasVisible = BeamMesh && BeamMesh->IsVisible();
        if (SpotLight) SpotLight->SetVisibility(false);
        if (BeamMesh) BeamMesh->SetVisibility(false);
    }
    VerticalVelocity = 0.0f;
    SecondsSincePlayerInput = 0.0f;
    return true;
}

void ASpaceLightPawn::SetAutoDescentDogRotation(FRotator RotationOffset, int32 TravelDirection)
{
    if (!bAutoDescending || !DogMesh || RotationOffset.ContainsNaN())
    {
        return;
    }

    AutoDescentTravelDirection = FMath::Clamp(TravelDirection, -1, 1);

    FRotator TargetOffset = RotationOffset;
    const int32 TargetDirection = AutoDescentTravelDirection != 0
        ? AutoDescentTravelDirection
        : (ForwardSpeed < 0.0f ? -1 : 1);
    if (TargetDirection != InitialDogTravelDirection)
    {
        TargetOffset.Yaw += 180.0f;
    }

    AutoDescentDogStart = DogMesh->GetRelativeRotation().Quaternion();
    AutoDescentDogEnd = TargetOffset.Quaternion() * InitialDogRotation;
    bRotateDogDuringDescent = !AutoDescentDogStart.Equals(AutoDescentDogEnd, KINDA_SMALL_NUMBER);
}

void ASpaceLightPawn::UpdateAutoDescent(float DeltaTime)
{
    AutoDescentElapsed = FMath::Min(
        AutoDescentElapsed + DeltaTime, AutoDescentDuration);
    const float Alpha = AutoDescentElapsed / AutoDescentDuration;
    const float SmoothAlpha = Alpha * Alpha * (3.0f - 2.0f * Alpha);
    const FVector NextLocation = FMath::Lerp(
        AutoDescentStart, AutoDescentEnd, SmoothAlpha);

    FHitResult Hit;
    MoveWithWaterContact(NextLocation, Hit);

    if (!bAutoDescending || bFailureInProgress)
    {
        return;
    }
    if (Hit.bBlockingHit)
    {
        if (!(bWaterContactAllowed && IsWaterSurfaceActor(Hit.GetActor())))
        {
            TriggerFailure();
        }
        return;
    }
    if (bRotateDogDuringDescent && DogMesh)
    {
        DogMesh->SetRelativeRotation(FQuat::Slerp(
            AutoDescentDogStart, AutoDescentDogEnd, SmoothAlpha));
    }
    if (Alpha >= 1.0f)
    {
        FinishAutoDescent();
    }
}

void ASpaceLightPawn::FinishAutoDescent()
{
    if (AutoDescentTravelDirection != 0)
    {
        ForwardSpeed = FMath::Abs(ForwardSpeed) * AutoDescentTravelDirection;
        UpdateLightDirection();
    }
    bAutoDescending = false;
    bWaitingAfterAutoDescent = bAutoDescentStopAtDestination;
    if (bWaitingAfterAutoDescent) bIsPressingDown = false;
    VerticalVelocity = 0.0f;
    SecondsSincePlayerInput = 0.0f;
    RestoreAutoDescentLight();
}

void ASpaceLightPawn::RestoreAutoDescentLight()
{
    if (!bAutoDescentLightHidden)
    {
        return;
    }
    if (SpotLight) SpotLight->SetVisibility(bAutoDescentSpotWasVisible);
    if (BeamMesh) BeamMesh->SetVisibility(bAutoDescentBeamWasVisible);
    bAutoDescentLightHidden = false;
}

void ASpaceLightPawn::StartPressDown()
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bWaitingForLevelStartInput)
    {
        if (!bLevelStartInputArmed || GetWorld()->GetTimeSeconds() < LevelStartInputReadyTime) return;
        bWaitingForLevelStartInput = false;
        VerticalVelocity = 0.f;
    }
    if (bAutoDescending)
    {
        bIsPressingDown = true;
        return;
    }

    SecondsSincePlayerInput = 0.0f;

    if (TitleFlow && TitleFlow->HandleStartInput())
    {
        return;
    }

    if (bFailureInProgress)
    {
        return;
    }

    bWaitingForRespawnInput = false;
    bWaitingAfterAutoDescent = false;
    bIsPressingDown = true;
}

void ASpaceLightPawn::StopPressDown()
{

    bIsPressingDown = false;

    if (VerticalVelocity < 0.0f)
    {
        VerticalVelocity = 0.0f;
    }
}

void ASpaceLightPawn::SweepLight(const FInputActionValue& Value)
{
    if (bLevelTransitionActive || bEndingSequenceActive) return;
    if (bAutoDescending || bWaitingAfterAutoDescent)
    {
        return;
    }

    if (TitleFlow && TitleFlow->IsBlockingLight())
    {
        return;
    }

    const float MouseY =
        Value.Get<float>() *
        (TitleFlow ? TitleFlow->GetSensitivity() : 1.0f);

    if (!FMath::IsNearlyZero(MouseY))
    {
        SecondsSincePlayerInput = 0.0f;
    }

    CurrentLightPitch += MouseY * LightSweepSpeed;

    CurrentLightPitch = FMath::Clamp(
        CurrentLightPitch,
        MinLightPitch,
        MaxLightPitch
    );

    if (SpotLight)
    {
        UpdateLightDirection();
    }
}

void ASpaceLightPawn::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ASpaceLightPawn::PausePressed);

    UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!EnhancedInputComponent)
    {
        return;
    }

    if (PressDownAction)
    {
        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Started,
            this,
            &ASpaceLightPawn::StartPressDown
        );

        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Completed,
            this,
            &ASpaceLightPawn::StopPressDown
        );

        EnhancedInputComponent->BindAction(
            PressDownAction,
            ETriggerEvent::Canceled,
            this,
            &ASpaceLightPawn::StopPressDown
        );
    }

    if (SweepLightAction)
    {
        EnhancedInputComponent->BindAction(
            SweepLightAction,
            ETriggerEvent::Triggered,
            this,
            &ASpaceLightPawn::SweepLight
        );
    }
}



bool ASpaceLightPawn::IsWaterSurfaceActor(const AActor* Actor) const
{
    if (!IsValid(Actor) || Actor == this) return false;
    if (Actor->ActorHasTag(TEXT("WaterSurface"))) return true;
    for (const TWeakObjectPtr<AActor>& WaterActor : RegisteredWaterSurfaces)
    {
        if (WaterActor.Get() == Actor) return true;
    }

    for (const UClass* Class = Actor->GetClass(); Class; Class = Class->GetSuperClass())
    {
        if (Class->GetPathName() == TEXT("/Script/Water.WaterBody")) return true;
    }
    return false;
}

void ASpaceLightPawn::RegisterWaterSurfaceActor(AActor* WaterActor)
{
    if (!IsValid(WaterActor) || WaterActor == this) return;
    RegisteredWaterSurfaces.AddUnique(WaterActor);
    if (bWaterContactAllowed) IgnoreWaterActorForMovement(WaterActor);
}

void ASpaceLightPawn::IgnoreWaterActorForMovement(AActor* Actor)
{
    if (!Capsule || !IsValid(Actor) || Capsule->GetMoveIgnoreActors().Contains(Actor)) return;
    Capsule->IgnoreActorWhenMoving(Actor, true);
    WaterMovementIgnores.AddUnique(Actor);
}

void ASpaceLightPawn::ClearWaterMovementIgnores()
{
    if (Capsule)
    {
        for (const TWeakObjectPtr<AActor>& Actor : WaterMovementIgnores)
        {
            if (Actor.IsValid()) Capsule->IgnoreActorWhenMoving(Actor.Get(), false);
        }
    }
    WaterMovementIgnores.Reset();
}

bool ASpaceLightPawn::SetWaterContactAllowed(bool bAllowed)
{
    if (bFailureInProgress ||
        (TitleFlow && TitleFlow->IsBlockingMovement())) return false;
    bWaterContactAllowed = bAllowed;
    if (!bAllowed)
    {
        ClearWaterMovementIgnores();
        return true;
    }
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (IsWaterSurfaceActor(*It)) IgnoreWaterActorForMovement(*It);
    }
    return true;
}

void ASpaceLightPawn::MoveWithWaterContact(const FVector& Destination, FHitResult& OutHit)
{
    for (int32 Attempt = 0; Attempt < 8; ++Attempt)
    {
        OutHit = FHitResult();
        SetActorLocation(Destination, true, &OutHit);
        if (bFailureInProgress || !OutHit.bBlockingHit ||
            !bWaterContactAllowed || !IsWaterSurfaceActor(OutHit.GetActor())) return;
        IgnoreWaterActorForMovement(OutHit.GetActor());
    }
}

void ASpaceLightPawn::UpdateCameraHorizontalOffset(float DeltaTime)
{
    if (!CameraBoom)
    {
        return;
    }

    const float LeftwardOffset = (bAutoCameraHorizontalOffset && ForwardSpeed < 0.0f)
        ? 2.0f * FMath::Max(0.0f, CameraHorizontalOffset)
        : 0.0f;
    const float DesiredY = BaseCameraSocketOffsetY - LeftwardOffset;

    FVector Offset = CameraBoom->SocketOffset;
    if (DeltaTime <= 0.0f || CameraHorizontalFollowSpeed <= 0.0f)
    {
        Offset.Y = DesiredY;
    }
    else
    {
        Offset.Y = FMath::FInterpTo(
            Offset.Y, DesiredY, DeltaTime, CameraHorizontalFollowSpeed);
    }
    CameraBoom->SocketOffset = Offset;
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

void ASpaceLightPawn::SetCameraCheckpoint(ALGCameraDistanceTrigger* Trigger,
    const FTransform& Spawn, float CameraDistance, const FVector& CameraLocation)
{
    SetCheckpointTransform(Spawn);
    CheckpointCameraTrigger = Trigger;
    CheckpointCameraDistance = CameraDistance;
    CheckpointCameraLocation = CameraLocation;
}

void ASpaceLightPawn::RestoreCheckpointCamera()
{
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
    if (CameraBoom) CameraBoom->TargetArmLength = CheckpointCameraDistance;
    if (Camera) Camera->SetRelativeLocation(CheckpointCameraLocation);
    if (ALGCameraDistanceTrigger* Trigger = CheckpointCameraTrigger.Get())
        Trigger->ApplyToPawn(this, true, false);
}


void ASpaceLightPawn::BeginLevelTransition()
{
    bLevelTransitionActive = true;
    bIsPressingDown = false;
    VerticalVelocity = 0.f;
    SetActorEnableCollision(false);
    HideLightForEnding();
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
}

void ASpaceLightPawn::HideLightForEnding()
{
    if (SpotLight) SpotLight->SetVisibility(false);
    if (BeamMesh) BeamMesh->SetVisibility(false);

    if (FlashlightRevealParameters)
    {
        UKismetMaterialLibrary::SetScalarParameterValue(
            this, FlashlightRevealParameters, TEXT("RevealEnabled"), 0.0f);
    }
}

bool ASpaceLightPawn::BeginEndingSequence()
{
    if (bEndingSequenceActive || bFailureInProgress || bAutoDescending ||
        (TitleFlow && TitleFlow->IsBlockingMovement())) return false;
    bEndingSequenceActive = true;
    bWaitingAfterAutoDescent = false;
    bWaitingForRespawnInput = false;
    bIsPressingDown = false;
    VerticalVelocity = 0.0f;
    SetActorEnableCollision(false);
    for (TActorIterator<ALGCameraDistanceTrigger> It(GetWorld()); It; ++It)
        It->CancelCameraBlend();
    return true;
}

void ASpaceLightPawn::PausePressed()
{
    if (TitleFlow)
    {
        TitleFlow->TogglePause();
        if (TitleFlow->IsPauseMenuOpen()) bIsPressingDown = false;
    }
}
