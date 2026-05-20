#pragma once

#include "CoreMinimal.h"
#include "MagicSpellTypes.generated.h"

UENUM(BlueprintType)
enum class EMagicSpellType : uint8
{
    None UMETA(DisplayName = "None"),
    Fire UMETA(DisplayName = "Fire"),
    Lightning UMETA(DisplayName = "Lightning"),
    Water UMETA(DisplayName = "Water")
};
