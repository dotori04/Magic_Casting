#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MutantChaseComponent.generated.h"

class AAIController;
class APawn;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class DELIVERY_API UMutantChaseComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMutantChaseComponent();

protected:
    virtual void BeginPlay() override;

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

private:
    void UpdateChase(float DeltaTime);
    void StartChase(APawn* TargetPawn);
    void StopChase();
    void RequestMoveToTarget();
    void Detonate();
    void ApplyDamageToTarget(APawn* TargetPawn) const;
    void KillOwnerByStat() const;

private:
    UPROPERTY(EditAnywhere, Category = "Mutant|Chase", meta = (ClampMin = "0.0", Units = "cm"))
    float DetectionRange = 1200.0f;

    UPROPERTY(EditAnywhere, Category = "Mutant|Chase", meta = (ClampMin = "0.0", Units = "cm"))
    float DetonateRange = 150.0f;

    UPROPERTY(EditAnywhere, Category = "Mutant|Chase", meta = (ClampMin = "0.0"))
    float DetonateDamage = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Mutant|Chase", meta = (ClampMin = "0.05", Units = "s"))
    float MoveRequestInterval = 0.25f;

    UPROPERTY(EditAnywhere, Category = "Mutant|Chase", meta = (ClampMin = "0.0", Units = "cm"))
    float MoveAcceptanceRadius = 80.0f;

    UPROPERTY(EditAnywhere, Category = "Mutant|Chase")
    bool bKillOwnerOnDetonate = true;

    UPROPERTY()
    APawn* CurrentTarget = nullptr;

    UPROPERTY()
    AAIController* OwnerAIController = nullptr;

    float MoveRequestElapsedTime = 0.0f;

    bool bIsChasing = false;
    bool bHasDetonated = false;
};
