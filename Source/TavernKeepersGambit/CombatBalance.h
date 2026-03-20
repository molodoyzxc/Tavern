#pragma once

#include "CombatBalance.generated.h"

USTRUCT(BlueprintType)
struct FCombatBalance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 HpPerStrength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PhysicalDamagePerStrength = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ArmorPerAgility = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EvasionPerAgility = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MagicalDamagePerIntelligence = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MagicalResistPerIntelligence = 1;
};

UCLASS()
class UCombatBalanceData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	FCombatBalance Balance;
};