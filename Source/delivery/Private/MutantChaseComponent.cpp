#include "MutantChaseComponent.h"

#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MagicStatComponent.h"

UMutantChaseComponent::UMutantChaseComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMutantChaseComponent::BeginPlay()
{
    Super::BeginPlay();

    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (OwnerPawn == nullptr)
    {
        return;
    }

    OwnerAIController = Cast<AAIController>(OwnerPawn->GetController());
}

void UMutantChaseComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bHasDetonated)
    {
        return;
    }

    UpdateChase(DeltaTime);
}

void UMutantChaseComponent::UpdateChase(float DeltaTime)
{
    AActor* OwnerActor = GetOwner();
    if (OwnerActor == nullptr)
    {
        return;
    }

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (PlayerPawn == nullptr)
    {
        StopChase();
        return;
    }

    const float DistanceToPlayer = FVector::Distance(
        OwnerActor->GetActorLocation(),
        PlayerPawn->GetActorLocation()
    );

    if (DistanceToPlayer <= DetonateRange)
    {
        CurrentTarget = PlayerPawn;
        Detonate();
        return;
    }

    if (DistanceToPlayer <= DetectionRange)
    {
        if (!bIsChasing)
        {
            StartChase(PlayerPawn);
        }

        MoveRequestElapsedTime += DeltaTime;
        if (MoveRequestElapsedTime >= MoveRequestInterval)
        {
            MoveRequestElapsedTime = 0.0f;
            RequestMoveToTarget();
        }

        return;
    }

    StopChase();
}

void UMutantChaseComponent::StartChase(APawn* TargetPawn)
{
    if (TargetPawn == nullptr)
    {
        return;
    }

    bIsChasing = true;
    CurrentTarget = TargetPawn;
    MoveRequestElapsedTime = MoveRequestInterval;

    RequestMoveToTarget();
}

void UMutantChaseComponent::StopChase()
{
    if (!bIsChasing)
    {
        return;
    }

    bIsChasing = false;
    CurrentTarget = nullptr;
    MoveRequestElapsedTime = 0.0f;

    if (OwnerAIController != nullptr)
    {
        OwnerAIController->StopMovement();
    }
}

void UMutantChaseComponent::RequestMoveToTarget()
{
    if (OwnerAIController == nullptr)
    {
        APawn* OwnerPawn = Cast<APawn>(GetOwner());
        OwnerAIController = OwnerPawn != nullptr
            ? Cast<AAIController>(OwnerPawn->GetController())
            : nullptr;
    }

    if (OwnerAIController == nullptr || CurrentTarget == nullptr)
    {
        return;
    }

    OwnerAIController->MoveToActor(
        CurrentTarget,
        MoveAcceptanceRadius,
        true,
        true,
        true,
        nullptr,
        true
    );
}

void UMutantChaseComponent::Detonate()
{
    if (bHasDetonated)
    {
        return;
    }

    bHasDetonated = true;
        
    APawn* TargetPawn = CurrentTarget;
    if (TargetPawn == nullptr)
    {
        TargetPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    }

    ApplyDamageToTarget(TargetPawn);

    if (OwnerAIController != nullptr)
    {
        OwnerAIController->StopMovement();
    }

    if (bKillOwnerOnDetonate)
    {
        KillOwnerByStat();
    }
}

void UMutantChaseComponent::ApplyDamageToTarget(APawn* TargetPawn) const
{
    if (TargetPawn == nullptr || DetonateDamage <= 0.0f)
    {
        return;
    }

    UMagicStatComponent* TargetStat = TargetPawn->FindComponentByClass<UMagicStatComponent>();
    if (TargetStat != nullptr)
    {
        TargetStat->ApplyDamage(DetonateDamage);
        return;
    }

    UGameplayStatics::ApplyDamage(
        TargetPawn,
        DetonateDamage,
        nullptr,
        GetOwner(),
        nullptr
    );
}

void UMutantChaseComponent::KillOwnerByStat() const
{
    AActor* OwnerActor = GetOwner();
    if (OwnerActor == nullptr)
    {
        return;
    }

    UMagicStatComponent* OwnerStat = OwnerActor->FindComponentByClass<UMagicStatComponent>();
    if (OwnerStat == nullptr || OwnerStat->IsDead())
    {
        return;
    }

    OwnerStat->ApplyDamage(OwnerStat->GetCurrentHealth());
}
