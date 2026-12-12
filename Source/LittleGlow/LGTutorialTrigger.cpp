#include "LGTutorialTrigger.h"
#include "LGLocalization.h"
#include "LGSpaceLightPawn.h"
#include "LGTitleFlow.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/TextBlock.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"

ALGTutorialTrigger::ALGTutorialTrigger()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickInterval = 0.1f;
    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent = TriggerBox;
    TriggerBox->SetBoxExtent(FVector(100.0f, 250.0f, 250.0f));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ALGTutorialTrigger::HandleBeginOverlap);
    TutorialWidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(
        TEXT("/Game/UI/WBP_DynamicTutorial.WBP_DynamicTutorial_C")));
}

void ALGTutorialTrigger::BeginPlay()
{
    Super::BeginPlay();
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
}

bool ALGTutorialTrigger::IsPawnInside(const ASpaceLightPawn* Pawn) const
{
    if (!Pawn) return false;
    const UCapsuleComponent* Capsule = Pawn->FindComponentByClass<UCapsuleComponent>();
    if (!Capsule) return false;
    const FVector Local = TriggerBox->GetComponentTransform().InverseTransformPositionNoScale(
        Capsule->GetComponentLocation());
    const FVector Extent = TriggerBox->GetScaledBoxExtent();
    const float Radius = Capsule->GetScaledCapsuleRadius();
    const float Segment = FMath::Max(0.f, Capsule->GetScaledCapsuleHalfHeight() - Radius);
    const FVector Separation(
        FMath::Max(FMath::Abs(Local.X) - Extent.X, 0.0),
        FMath::Max(FMath::Abs(Local.Y) - Extent.Y, 0.0),
        FMath::Max(FMath::Abs(Local.Z) - Extent.Z - Segment, 0.0));
    return Separation.SizeSquared() <= FMath::Square(Radius);
}

void ALGTutorialTrigger::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    ASpaceLightPawn* Pawn = Cast<ASpaceLightPawn>(OtherActor);
    if (!Pawn || OtherComponent != Pawn->GetRootComponent()) return;
    TryShowTutorial(Pawn);
}

void ALGTutorialTrigger::TryShowTutorial(ASpaceLightPawn* Pawn)
{
    if (!Pawn || bWaitingForExit || ActiveWidget
        || (bTriggerOnce && bHasTriggered)) return;
    if (const UCosmosTitleFlow* Opening = Pawn->FindComponentByClass<UCosmosTitleFlow>())
        if (Opening->IsBlockingMovement()) return;
    APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
    if (!PC || !PC->IsLocalController()) return;
    UClass* WidgetClass = TutorialWidgetClass.LoadSynchronous();
    if (!WidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("LG Tutorial %s: Tutorial Widget Class cannot be loaded."), *GetName());
        return;
    }
    ActiveWidget = CreateWidget<UUserWidget>(PC, WidgetClass);
    if (!ActiveWidget) return;
    if (!Cast<UTextBlock>(ActiveWidget->GetWidgetFromName(TEXT("TutorialMessage"))))
    {
        UE_LOG(LogTemp, Warning, TEXT("LG Tutorial: widget needs a TextBlock named TutorialMessage"));
        CloseTutorial();
        return;
    }
    bHasTriggered = true;
    bWaitingForExit = true;
    Elapsed = 0.0f;
    ActiveWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    ActiveWidget->SetRenderOpacity(FadeInDuration > 0.0f ? 0.0f : 1.0f);
    RefreshLanguageText();
    ActiveWidget->AddToPlayerScreen(50);
    if (ULGLocalizationSubsystem* Loc = GetGameInstance()->GetSubsystem<ULGLocalizationSubsystem>())
        Loc->OnLanguageChanged.AddUniqueDynamic(this, &ALGTutorialTrigger::RefreshLanguageText);
    SetActorTickEnabled(true);
    SetActorTickInterval(0.0f);
}

void ALGTutorialTrigger::RefreshLanguageText()
{
    if (!ActiveWidget) return;
    UTextBlock* Label = Cast<UTextBlock>(ActiveWidget->GetWidgetFromName(TEXT("TutorialMessage")));
    if (Label)
        if (ULGLocalizationSubsystem* Loc = GetGameInstance()->GetSubsystem<ULGLocalizationSubsystem>())
            Label->SetText(Loc->GetLocalizedText(TutorialTextKey));
}

void ALGTutorialTrigger::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ASpaceLightPawn* Pawn = Cast<ASpaceLightPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
    const bool bInside = IsPawnInside(Pawn);
    if (!bInside) bWaitingForExit = false;
    if (!ActiveWidget)
    {
        if (bInside) TryShowTutorial(Pawn);
        return;
    }
    Elapsed += DeltaSeconds;
    const float In = FMath::Max(0.0f, FadeInDuration);
    const float Hold = FMath::Max(0.0f, DisplayDuration);
    const float Out = FMath::Max(0.0f, FadeOutDuration);
    if (Elapsed >= In + Hold + Out) { CloseTutorial(); return; }
    const float Opacity = Elapsed < In ? Elapsed / In
        : (Elapsed < In + Hold || Out <= 0.0f ? 1.0f : 1.0f - (Elapsed - In - Hold) / Out);
    ActiveWidget->SetRenderOpacity(FMath::Clamp(Opacity, 0.0f, 1.0f));
}

void ALGTutorialTrigger::CloseTutorial()
{
    if (UGameInstance* GI = GetGameInstance())
        if (ULGLocalizationSubsystem* Loc = GI->GetSubsystem<ULGLocalizationSubsystem>())
            Loc->OnLanguageChanged.RemoveDynamic(this, &ALGTutorialTrigger::RefreshLanguageText);
    if (ActiveWidget) { ActiveWidget->RemoveFromParent(); ActiveWidget = nullptr; }
    SetActorTickInterval(0.1f);
    SetActorTickEnabled(!(bTriggerOnce && bHasTriggered));
}

void ALGTutorialTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CloseTutorial();
    Super::EndPlay(EndPlayReason);
}
