#include "LGEndingSleepTrigger.h"
#include "LGSpaceLightPawn.h"
#include "Components/BoxComponent.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Camera/PlayerCameraManager.h"

ALGEndingSleepTrigger::ALGEndingSleepTrigger()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    TriggerBox=CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    RootComponent=TriggerBox;
    TriggerBox->SetBoxExtent(FVector(100,200,200));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
    TriggerBox->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Overlap);
    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this,&ALGEndingSleepTrigger::HandleOverlap);

}

void ALGEndingSleepTrigger::BeginPlay()
{
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    TriggerBox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
    Super::BeginPlay();
    if (!IsValid(FloatTarget) || !IsValid(SleepTarget))
        UE_LOG(LogTemp, Warning, TEXT("Ending Landing Trigger %s: Float Target and Landing Target must both be assigned."), *GetName());
}

void ALGEndingSleepTrigger::HandleOverlap(UPrimitiveComponent*, AActor* Other,
    UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
    ASpaceLightPawn* Pawn=Cast<ASpaceLightPawn>(Other);
    if(Phase!=0 || !Pawn || Pawn!=UGameplayStatics::GetPlayerPawn(this,0) ||
        OtherComp!=Pawn->GetRootComponent()) return;
    if(!IsValid(FloatTarget) || !IsValid(SleepTarget))
    {
        UE_LOG(LogTemp,Warning,TEXT("Ending Landing Trigger %s: assign Float Target and Landing Target."),*GetName());
        return;
    }
    if(!Pawn->BeginEndingSequence()) return;
    ActivePawn=Pawn;
    StartLocation=Pawn->GetActorLocation();FloatLocation=FloatTarget->GetActorLocation();
    LandLocation=SleepTarget->GetActorLocation()+FVector(0,0,LandingHeight);
    Elapsed=0.f;Phase=1;
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorTickEnabled(true);
}

void ALGEndingSleepTrigger::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    Elapsed+=DeltaTime;
    if (Phase==3 || Phase==4)
    {
        if (Phase==3 && Elapsed >= FMath::Max(TitleDelay,0.f))
        {
            if (IsValid(EndingTitleWidget))
                if (UWidget* Title=EndingTitleWidget->GetWidgetFromName(TEXT("EndingTitleArtwork"))) Title->SetRenderOpacity(1.f);
            Phase=4;
        }
        
        if (Elapsed >= FMath::Max(ReturnInputDelay,0.f))
        {
            APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
            if (PC && PC->WasInputKeyJustPressed(EKeys::SpaceBar))
            {
                if (!ReturnToTitleLevel.IsNull())
                {
                    Phase=5;
                    SetActorTickEnabled(false);
                    UGameplayStatics::OpenLevelBySoftObjectPtr(this,ReturnToTitleLevel);
                }
                else UE_LOG(LogTemp,Warning,TEXT("Ending Trigger %s: assign Return To Title Level."),*GetName());
            }
        }
        return;
    }
    ASpaceLightPawn* Pawn=ActivePawn.Get();
    if(!Pawn){SetActorTickEnabled(false);return;}
    if(Phase==1 || Phase==2)
    {
        const float Duration=FMath::Max(Phase==1?FloatDuration:DescentDuration,.01f);
        const float Alpha=FMath::Clamp(Elapsed/Duration,0.f,1.f);
        const float Smooth=Alpha*Alpha*(3.f-2.f*Alpha);
        Pawn->SetActorLocation(FMath::Lerp(Phase==1?StartLocation:FloatLocation,
            Phase==1?FloatLocation:LandLocation,Smooth),false,nullptr,ETeleportType::TeleportPhysics);
        if(Alpha>=1.f)
        {
            Elapsed=0.f;
            if(Phase==1) Phase=2;
            else
            {
               
                Pawn->SetActorLocation(LandLocation,false,nullptr,ETeleportType::TeleportPhysics);
                Phase=3;
                
                ShowEndingTitleScreen();
                if (EndingTitleWidget && TitleDelay <= 0.f)
                {
                    if (UWidget* Title = EndingTitleWidget->GetWidgetFromName(TEXT("EndingTitleArtwork"))) Title->SetRenderOpacity(1.f);
                    Phase=4;
                }
            }
        }
    }
}

bool ALGEndingSleepTrigger::ShowEndingTitleScreen()
{
    APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
    UClass* WidgetClass=EndingTitleWidgetClass.LoadSynchronous();
    if (!PC || !PC->IsLocalController() || !WidgetClass)
    {
        UE_LOG(LogTemp,Error,TEXT("Ending Trigger %s: ending UI class could not load: %s. Check cooked UI assets."),
            *GetName(), *EndingTitleWidgetClass.ToSoftObjectPath().ToString());
        if (PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(1.f, 1.f, 0.f, FLinearColor::Black, false, true);
        if (ASpaceLightPawn* Pawn = ActivePawn.Get()) Pawn->HideLightForEnding();
        return false;
    }
    EndingTitleWidget=CreateWidget<UUserWidget>(PC,WidgetClass);
    if (!EndingTitleWidget) return false;
    if (UWidget* Title=EndingTitleWidget->GetWidgetFromName(TEXT("EndingTitleArtwork"))) Title->SetRenderOpacity(0.f);
    if (ASpaceLightPawn* Pawn = ActivePawn.Get()) Pawn->HideLightForEnding();
    EndingTitleWidget->AddToViewport(10000);
    PC->SetInputMode(FInputModeGameOnly());
    PC->bShowMouseCursor=false;
    return true;
}
