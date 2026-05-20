#include "MagicStatComponent.h"

UMagicStatComponent::UMagicStatComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMagicStatComponent::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealth;
    CurrentMana = MaxMana;

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
    OnManaChanged.Broadcast(CurrentMana, MaxMana);
}

void UMagicStatComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bIsDead || ManaRegenPerSecond <= 0.0f || CurrentMana >= MaxMana)
    {
        return;
    }

    RecoverMana(ManaRegenPerSecond * DeltaTime);
}

void UMagicStatComponent::ApplyDamage(float DamageAmount)
{
    if (DamageAmount <= 0.0f || bIsDead)
    {
        return;
    }

    SetCurrentHealth(CurrentHealth - DamageAmount);

    if (CurrentHealth <= 0.0f && !bIsDead)
    {
        bIsDead = true;
        OnStatOwnerDead.Broadcast();
    }
}

void UMagicStatComponent::Heal(float HealAmount)
{
    if (HealAmount <= 0.0f || bIsDead)
    {
        return;
    }

    SetCurrentHealth(CurrentHealth + HealAmount);
}

bool UMagicStatComponent::ConsumeMana(float ManaCost)
{
    if (ManaCost <= 0.0f)
    {
        return true;
    }

    if (CurrentMana < ManaCost)
    {
        return false;
    }

    SetCurrentMana(CurrentMana - ManaCost);
    return true;
}

void UMagicStatComponent::RecoverMana(float ManaAmount)
{
    if (ManaAmount <= 0.0f)
    {
        return;
    }

    SetCurrentMana(CurrentMana + ManaAmount);
}

bool UMagicStatComponent::IsDead() const
{
    return bIsDead;
}

float UMagicStatComponent::GetHealthPercent() const
{
    if (MaxHealth <= 0.0f)
    {
        return 0.0f;
    }

    return CurrentHealth / MaxHealth;
}

float UMagicStatComponent::GetManaPercent() const
{
    if (MaxMana <= 0.0f)
    {
        return 0.0f;
    }

    return CurrentMana / MaxMana;
}

float UMagicStatComponent::GetCurrentHealth() const
{
    return CurrentHealth;
}

float UMagicStatComponent::GetMaxHealth() const
{
    return MaxHealth;
}

float UMagicStatComponent::GetCurrentMana() const
{
    return CurrentMana;
}

float UMagicStatComponent::GetMaxMana() const
{
    return MaxMana;
}

void UMagicStatComponent::SetCurrentHealth(float NewHealth)
{
    CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaxHealth);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UMagicStatComponent::SetCurrentMana(float NewMana)
{
    CurrentMana = FMath::Clamp(NewMana, 0.0f, MaxMana);
    OnManaChanged.Broadcast(CurrentMana, MaxMana);
}
