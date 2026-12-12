#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LGWaterContactTrigger.generated.h"

class ASpaceLightPawn;
class UBoxComponent;
class UPrimitiveComponent;

UCLASS(meta = (DisplayName = "LG Water Contact Trigger"))
class LITTLEGLOW_API ALGWaterContactTrigger : public AActor
{
    GENERATED_BODY()
public:
    ALGWaterContactTrigger();
    virtual void Tick(float DeltaTime) override;
    void RefreshForPawn(ASpaceLightPawn* Pawn);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water Contact",
        meta = (DisplayName = "Allow Water Contact",
            ToolTip = "Enabled: allow the dog to touch and pass through water. Disabled: restore water collision failure. The setting lasts until another trigger or respawn."))
    bool bAllowWaterContact = true;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Water Contact",
        meta = (ToolTip = "Optional custom water surface actors. UE Water Body actors are detected automatically. Assign only the water surface, not terrain or other obstacles."))
    TArray<TObjectPtr<AActor>> WaterSurfaceActors;

private:
    TWeakObjectPtr<ASpaceLightPawn> PendingPawn;

    UFUNCTION()
    void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
