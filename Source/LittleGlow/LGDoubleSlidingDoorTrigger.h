#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGDoubleSlidingDoorTrigger.generated.h"

class UBoxComponent;
class USoundBase;

UCLASS()
class LITTLEGLOW_API ALGDoubleSlidingDoorTrigger : public AActor
{
    GENERATED_BODY()

public:
    ALGDoubleSlidingDoorTrigger();

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Door")
    void ResetDoor();

    UFUNCTION(BlueprintCallable, Category = "Door")
    void OpenDoorImmediately();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Door")
    TObjectPtr<AActor> LeftDoor;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Door")
    TObjectPtr<AActor> RightDoor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
    FVector LeftDoorMoveOffset = FVector(-200.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
    FVector RightDoorMoveOffset = FVector(200.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door",
        meta = (ClampMin = "0.01", Units = "s"))
    float OpenDuration = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<USoundBase> DoorOpenSound;

private:
    UFUNCTION()
    void HandleTriggerBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    void StartOpening();
    void SetDoorMovable(AActor* DoorActor);

    FVector LeftDoorStartLocation = FVector::ZeroVector;
    FVector RightDoorStartLocation = FVector::ZeroVector;

    FVector LeftDoorTargetLocation = FVector::ZeroVector;
    FVector RightDoorTargetLocation = FVector::ZeroVector;

    float OpenElapsedTime = 0.0f;

    bool bDoorLocationsInitialized = false;
    bool bPendingImmediateOpen = false;
    bool bOpening = false;
    bool bOpened = false;
};
