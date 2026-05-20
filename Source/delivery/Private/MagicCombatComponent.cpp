#include "MagicCombatComponent.h"
#include "MagicStatComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SplineComponent.h"
#include "DrawDebugHelpers.h"



UMagicCombatComponent::UMagicCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UMagicCombatComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UMagicCombatComponent::StartCastMagic(EMagicSpellType SpellType)
{
    if (SpellType == EMagicSpellType::None)
    {
        UE_LOG(LogTemp, Warning, TEXT("Invalid magic spell."));
        return;
    }

    if (GetWorld() == nullptr)
    {
        return;
    }

    UMagicStatComponent* OwnerStatComponent = GetOwner() != nullptr
        ? GetOwner()->FindComponentByClass<UMagicStatComponent>()
        : nullptr;

    if (OwnerStatComponent != nullptr && OwnerStatComponent->IsDead())
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot cast magic because owner is dead."));
        return;
    }

    const float ManaCost = GetManaCost(SpellType);
    if (OwnerStatComponent != nullptr && !OwnerStatComponent->ConsumeMana(ManaCost))
    {
        UE_LOG(LogTemp, Warning, TEXT("Not enough mana to cast magic. Cost: %.1f"), ManaCost);
        return;
    }

    PendingSpellType = SpellType;

    GetWorld()->GetTimerManager().ClearTimer(CastTimerHandle);
    GetWorld()->GetTimerManager().SetTimer(
        CastTimerHandle,
        this,
        &UMagicCombatComponent::FinishCastMagic,
        CastTime,
        false
    );

    OnMagicCastStarted.Broadcast(PendingSpellType);

    UE_LOG(LogTemp, Log, TEXT("Start casting magic."));
}

bool UMagicCombatComponent::IsCastingMagic() const
{
    const UWorld* World = GetWorld();
    return World != nullptr
        && PendingSpellType != EMagicSpellType::None
        && World->GetTimerManager().IsTimerActive(CastTimerHandle);
}

float UMagicCombatComponent::GetCastRemainingTime() const
{
    const UWorld* World = GetWorld();
    if (World == nullptr || !World->GetTimerManager().TimerExists(CastTimerHandle))
    {
        return 0.0f;
    }

    return FMath::Max(0.0f, World->GetTimerManager().GetTimerRemaining(CastTimerHandle));
}

float UMagicCombatComponent::GetCastProgress() const
{
    if (!IsCastingMagic() || CastTime <= 0.0f)
    {
        return 0.0f;
    }

    const float RemainingTime = GetCastRemainingTime();
    return FMath::Clamp(1.0f - RemainingTime / CastTime, 0.0f, 1.0f);
}

float UMagicCombatComponent::GetCastTime() const
{
    return CastTime;
}

EMagicSpellType UMagicCombatComponent::GetPendingSpellType() const
{
    return PendingSpellType;
}

float UMagicCombatComponent::GetManaCost(EMagicSpellType SpellType) const
{
    switch (SpellType)
    {
    case EMagicSpellType::Fire:
        return FireManaCost;

    case EMagicSpellType::Lightning:
        return LightningManaCost;

    case EMagicSpellType::Water:
        return WaterManaCost;

    default:
        return 0.0f;
    }
}

void UMagicCombatComponent::FinishCastMagic()
{
    if (PendingSpellType == EMagicSpellType::None)
    {
        return;
    }

    const EMagicSpellType FinishedSpellType = PendingSpellType;
    FireLineTraceMagic();
    PendingSpellType = EMagicSpellType::None;
    OnMagicCastFinished.Broadcast(FinishedSpellType);
}

void UMagicCombatComponent::FireLineTraceMagic()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (OwnerPawn == nullptr)
    {
        return;
    }

    AController* OwnerController = OwnerPawn->GetController();
    if (OwnerController == nullptr)
    {
        return;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    OwnerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

    const FVector TraceStart = ViewLocation;
    const FVector TraceDirection = ViewRotation.Vector();
    const FVector TraceEnd = TraceStart + TraceDirection * TraceDistance;

    FHitResult HitResult;

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(OwnerPawn);
    QueryParams.bTraceComplex = true;

    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        TraceStart,
        TraceEnd,
        ECC_Visibility,
        QueryParams
    );

    DrawDebugLine(
        GetWorld(),
        TraceStart,
        TraceEnd,
        bHit ? FColor::Red : FColor::Blue,
        false,
        2.0f,
        0,
        2.0f
    );

    const FVector EffectLocation = bHit ? HitResult.ImpactPoint : TraceEnd;
    const FVector EffectDirection = bHit ? HitResult.ImpactNormal : -TraceDirection;

    const FVector BeamStartLocation = GetMagicEffectStartLocation();
    SpawnBeamEffect(BeamStartLocation, EffectLocation, TraceDirection);
    SpawnImpactEffect(EffectLocation, EffectDirection);

    if (!bHit)
    {
        UE_LOG(LogTemp, Log, TEXT("Magic line trace missed."));
        return;
    }

    AActor* HitActor = HitResult.GetActor();
    if (HitActor == nullptr)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("Magic hit actor: %s"),
        *HitActor->GetName()
    );

    UMagicStatComponent* HitStatComponent = HitActor->FindComponentByClass<UMagicStatComponent>();
    if (HitStatComponent != nullptr)
    {
        HitStatComponent->ApplyDamage(MagicDamage);
        return;
    }

    UGameplayStatics::ApplyDamage(HitActor, MagicDamage, OwnerController, OwnerPawn, nullptr);
}

FVector UMagicCombatComponent::GetMagicEffectStartLocation() const
{
    const AActor* OwnerActor = GetOwner();
    if (OwnerActor == nullptr)
    {
        return FVector::ZeroVector;
    }

    const APawn* OwnerPawn = Cast<APawn>(OwnerActor);
    const USkeletalMeshComponent* MeshComponent = OwnerPawn != nullptr
        ? OwnerPawn->FindComponentByClass<USkeletalMeshComponent>()
        : OwnerActor->FindComponentByClass<USkeletalMeshComponent>();

    if (MeshComponent != nullptr && MeshComponent->DoesSocketExist(MagicMuzzleSocketName))
    {
        return MeshComponent->GetSocketLocation(MagicMuzzleSocketName);
    }

    return OwnerActor->GetActorLocation() + OwnerActor->GetActorForwardVector() * 80.0f;
}

UNiagaraSystem* UMagicCombatComponent::GetBeamEffect() const
{
    switch (PendingSpellType)
    {
    case EMagicSpellType::Fire:
        return FireBeamEffect;

    case EMagicSpellType::Lightning:
        return LightningBeamEffect;

    default:
        return nullptr;
    }
}

TSubclassOf<AActor> UMagicCombatComponent::GetBeamActorClass() const
{
    switch (PendingSpellType)
    {
    case EMagicSpellType::Fire:
        return FireBeamActorClass;

    case EMagicSpellType::Lightning:
        return LightningBeamActorClass;

    case EMagicSpellType::Water:
        return WaterBeamActorClass;

    default:
        return nullptr;
    }
}

void UMagicCombatComponent::SpawnImpactEffect(const FVector& SpawnLocation, const FVector& EffectDirection) const
{
    UNiagaraSystem* EffectToSpawn = nullptr;

    switch (PendingSpellType)
    {
    case EMagicSpellType::Fire:
        EffectToSpawn = FireImpactEffect;
        break;

    default:
        break;
    }

    if (EffectToSpawn == nullptr || GetWorld() == nullptr)
    {
        return;
    }

    const FRotator SpawnRotation = EffectDirection.Rotation();

    UNiagaraComponent* ImpactComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        GetWorld(),
        EffectToSpawn,
        SpawnLocation,
        SpawnRotation
    );

    ApplyNiagaraEffectSettings(ImpactComponent, ImpactEffectLifeTime);
}

void UMagicCombatComponent::SpawnBeamEffect(const FVector& StartLocation, const FVector& EndLocation, const FVector& Direction) const
{
    if (GetBeamActorClass() != nullptr)
    {
        SpawnSplineBeamActor(StartLocation, EndLocation, Direction);
        return;
    }

    UNiagaraSystem* EffectToSpawn = GetBeamEffect();
    if (EffectToSpawn == nullptr || GetWorld() == nullptr)
    {
        return;
    }

    UNiagaraComponent* BeamComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        GetWorld(),
        EffectToSpawn,
        StartLocation,
        Direction.Rotation()
    );

    if (BeamComponent == nullptr)
    {
        return;
    }

    BeamComponent->SetVectorParameter(BeamStartParameterName, StartLocation);
    BeamComponent->SetVectorParameter(BeamEndParameterName, EndLocation);
    ApplyNiagaraEffectSettings(BeamComponent, BeamEffectLifeTime);
}

void UMagicCombatComponent::SpawnSplineBeamActor(const FVector& StartLocation, const FVector& EndLocation, const FVector& Direction) const
{
    UWorld* World = GetWorld();
    TSubclassOf<AActor> BeamActorClass = GetBeamActorClass();
    if (World == nullptr || BeamActorClass == nullptr)
    {
        return;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = GetOwner();
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AActor* BeamActor = World->SpawnActor<AActor>(
        BeamActorClass,
        StartLocation,
        Direction.Rotation(),
        SpawnParameters
    );

    if (BeamActor == nullptr)
    {
        return;
    }

    BeamActor->CustomTimeDilation = EffectPlayRate;

    if (BeamEffectLifeTime > 0.0f)
    {
        BeamActor->SetLifeSpan(BeamEffectLifeTime);
    }

    USplineComponent* SplineComponent = BeamActor->FindComponentByClass<USplineComponent>();
    if (SplineComponent == nullptr)
    {
        return;
    }

    SplineComponent->ClearSplinePoints(false);
    SplineComponent->AddSplinePoint(StartLocation, ESplineCoordinateSpace::World, false);
    SplineComponent->AddSplinePoint(EndLocation, ESplineCoordinateSpace::World, true);
    SplineComponent->SetSplinePointType(0, ESplinePointType::Linear, false);
    SplineComponent->SetSplinePointType(1, ESplinePointType::Linear, true);
    SplineComponent->UpdateSpline();
}

void UMagicCombatComponent::ApplyNiagaraEffectSettings(UNiagaraComponent* NiagaraComponent, float LifeTime) const
{
    if (NiagaraComponent == nullptr)
    {
        return;
    }

    NiagaraComponent->SetFloatParameter(EffectPlayRateParameterName, EffectPlayRate);

    if (LifeTime <= 0.0f || GetWorld() == nullptr)
    {
        return;
    }

    TWeakObjectPtr<UNiagaraComponent> WeakNiagaraComponent = NiagaraComponent;
    GetWorld()->GetTimerManager().SetTimerForNextTick(
        FTimerDelegate::CreateLambda([WeakNiagaraComponent, LifeTime]()
        {
            if (!WeakNiagaraComponent.IsValid())
            {
                return;
            }

            UWorld* ComponentWorld = WeakNiagaraComponent->GetWorld();
            if (ComponentWorld == nullptr)
            {
                return;
            }

            FTimerHandle DestroyTimerHandle;
            ComponentWorld->GetTimerManager().SetTimer(
                DestroyTimerHandle,
                FTimerDelegate::CreateLambda([WeakNiagaraComponent]()
                {
                    if (WeakNiagaraComponent.IsValid())
                    {
                        WeakNiagaraComponent->Deactivate();
                        WeakNiagaraComponent->DestroyComponent();
                    }
                }),
                LifeTime,
                false
            );
        })
    );
}
