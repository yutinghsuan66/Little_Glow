#include "LGSpaceLightPawn.h"

#include "LGTitleFlow.h"
#include "LGVideoSettings.h"
#include "LGLevelEntranceFade.h"
#include "LGBeamOcclusionComponent.h"
#include "LGEnvironmentManager.h"
#include "LGCameraDistanceTrigger.h"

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
#include "EnhancedInputSubsystems.h"
#include "Engine/StaticMesh.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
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

void ASpaceLightPawn::PausePressed()
{
    if (TitleFlow)
    {
        TitleFlow->TogglePause();
        if (TitleFlow->IsPauseMenuOpen()) bIsPressingDown = false;
    }
}
