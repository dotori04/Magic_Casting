#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MagicStatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnManaChanged, float, CurrentMana, float, MaxMana);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStatOwnerDead);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class DELIVERY_API UMagicStatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMagicStatComponent();

    UFUNCTION(BlueprintCallable, Category = "Magic Stat")
    void ApplyDamage(float DamageAmount);

    UFUNCTION(BlueprintCallable, Category = "Magic Stat")
    void Heal(float HealAmount);

    UFUNCTION(BlueprintCallable, Category = "Magic Stat")
    bool ConsumeMana(float ManaCost);

    UFUNCTION(BlueprintCallable, Category = "Magic Stat")
    void RecoverMana(float ManaAmount);

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    bool IsDead() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetHealthPercent() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetManaPercent() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetCurrentHealth() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetCurrentMana() const;

    UFUNCTION(BlueprintPure, Category = "Magic Stat")
    float GetMaxMana() const;

    UPROPERTY(BlueprintAssignable, Category = "Magic Stat")
    FOnHealthChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Magic Stat")
    FOnManaChanged OnManaChanged;

    UPROPERTY(BlueprintAssignable, Category = "Magic Stat")
    FOnStatOwnerDead OnStatOwnerDead;

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

private:
    void SetCurrentHealth(float NewHealth);
    void SetCurrentMana(float NewMana);

private:
    UPROPERTY(EditAnywhere, Category = "Magic Stat", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Stat", meta = (ClampMin = "0.0"))
    float MaxMana = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "Magic Stat")
    float CurrentHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "Magic Stat")
    float CurrentMana = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Stat|Mana", meta = (ClampMin = "0.0"))
    float ManaRegenPerSecond = 5.0f;

    bool bIsDead = false;
};
