#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MagicSpellTypes.h"
#include "NiagaraSystem.h"
#include "MagicCombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMagicCastStarted, EMagicSpellType, SpellType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMagicCastFinished, EMagicSpellType, SpellType);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class DELIVERY_API UMagicCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMagicCombatComponent();

    UFUNCTION(BlueprintCallable, Category = "Magic Combat")
    void StartCastMagic(EMagicSpellType SpellType);

    UFUNCTION(BlueprintPure, Category = "Magic Combat|Casting")
    bool IsCastingMagic() const;

    UFUNCTION(BlueprintPure, Category = "Magic Combat|Casting")
    float GetCastRemainingTime() const;

    UFUNCTION(BlueprintPure, Category = "Magic Combat|Casting")
    float GetCastProgress() const;

    UFUNCTION(BlueprintPure, Category = "Magic Combat|Casting")
    float GetCastTime() const;

    UFUNCTION(BlueprintPure, Category = "Magic Combat|Casting")
    EMagicSpellType GetPendingSpellType() const;

    UPROPERTY(BlueprintAssignable, Category = "Magic Combat|Casting")
    FOnMagicCastStarted OnMagicCastStarted;

    UPROPERTY(BlueprintAssignable, Category = "Magic Combat|Casting")
    FOnMagicCastFinished OnMagicCastFinished;

protected:
    virtual void BeginPlay() override;

private:
    void FinishCastMagic();
    void FireLineTraceMagic();
    float GetManaCost(EMagicSpellType SpellType) const;
    FVector GetMagicEffectStartLocation() const;
    UNiagaraSystem* GetBeamEffect() const;
    TSubclassOf<AActor> GetBeamActorClass() const;
    void SpawnImpactEffect(const FVector& SpawnLocation, const FVector& EffectDirection) const;
    void SpawnBeamEffect(const FVector& StartLocation, const FVector& EndLocation, const FVector& Direction) const;
    void SpawnSplineBeamActor(const FVector& StartLocation, const FVector& EndLocation, const FVector& Direction) const;
    void ApplyNiagaraEffectSettings(UNiagaraComponent* NiagaraComponent, float LifeTime) const;

private:
    UPROPERTY(EditAnywhere, Category = "Magic Combat")
    float CastTime = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat")
    float TraceDistance = 3000.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat")
    float MagicDamage = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Cost", meta = (ClampMin = "0.0"))
    float FireManaCost = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Cost", meta = (ClampMin = "0.0"))
    float LightningManaCost = 25.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Cost", meta = (ClampMin = "0.0"))
    float WaterManaCost = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    UNiagaraSystem* FireImpactEffect = nullptr;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    UNiagaraSystem* FireBeamEffect = nullptr;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    UNiagaraSystem* LightningBeamEffect = nullptr;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    UNiagaraSystem* WaterBeamEffect = nullptr;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    TSubclassOf<AActor> FireBeamActorClass;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    TSubclassOf<AActor> LightningBeamActorClass;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    TSubclassOf<AActor> WaterBeamActorClass;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    FName MagicMuzzleSocketName = TEXT("MagicMuzzle");

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    FName BeamStartParameterName = TEXT("BeamStart");

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    FName BeamEndParameterName = TEXT("BeamEnd");

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect", meta = (ClampMin = "0.01"))
    float EffectPlayRate = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect", meta = (ClampMin = "0.0"))
    float BeamEffectLifeTime = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect", meta = (ClampMin = "0.0"))
    float ImpactEffectLifeTime = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Combat|Effect")
    FName EffectPlayRateParameterName = TEXT("EffectPlayRate");

    UPROPERTY()
    EMagicSpellType PendingSpellType = EMagicSpellType::None;

    FTimerHandle CastTimerHandle;
};
