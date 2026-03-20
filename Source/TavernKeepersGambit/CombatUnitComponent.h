#pragma once

#include "CombatBalance.h"
#include "SoundPlayer.h"
#include "Items/ItemSystem.h"
#include "Animation/AnimMontage.h"

#include "CombatUnitComponent.generated.h"	

UENUM(BlueprintType)
enum class EAttackRange : uint8
{
	Melee,
	Range,
};

USTRUCT(BlueprintType)
struct FAttackDamage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Physical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Magical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Pure = 0;
};

USTRUCT(BlueprintType)
struct FAttackDamageResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RawPhysical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RawMagical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RawPure = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DealtPhysical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DealtMagical = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DealtPure = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DealtTotal = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bPhysicalDodged = false;
};

USTRUCT(BlueprintType)
struct FUnitStats
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BaseMaxHp = 100;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BasePhysicalDamage = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BaseMagicDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BasePureDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BaseArmor = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	int32 BaseMagicResist = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base")
	float BaseEvasionChance = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attributes")
	int32 Strength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attributes")
	int32 Agility = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attributes")
	int32 Intelligence = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusMaxHp = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusPhysicalDamage = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusMagicDamage = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusPureDamage = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusArmor = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusMagicResist = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	float BonusEvasionChance = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusStrength = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusAgility = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bonuses")
	int32 BonusIntelligence = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Runtime")
	int32 Hp = 100;

	int32 GetMaxHp(const UCombatBalanceData& Balance) const
	{
		const int32 TotalStrength = Strength + BonusStrength;
		return BaseMaxHp + TotalStrength * Balance.Balance.HpPerStrength + BonusMaxHp;
	}

	int32 GetArmor(const UCombatBalanceData& Balance) const
	{
		const int32 TotalAgility = Agility + BonusAgility;
		return BaseArmor + TotalAgility * Balance.Balance.ArmorPerAgility + BonusArmor;
	}

	float GetEvasionChance(const UCombatBalanceData& Balance) const
	{
		const int32 TotalAgility = Agility + BonusAgility;
		return BaseEvasionChance + TotalAgility * Balance.Balance.EvasionPerAgility + BonusEvasionChance;
	}

	int32 GetPhysicalDamage(const UCombatBalanceData& Balance) const
	{
		const int32 TotalStrength = Strength + BonusStrength;
		return BasePhysicalDamage + TotalStrength * Balance.Balance.PhysicalDamagePerStrength + BonusPhysicalDamage;
	}

	int32 GetMagicDamage(const UCombatBalanceData& Balance) const
	{
		const int32 TotalIntelligence = Intelligence + BonusIntelligence;
		return BaseMagicDamage + TotalIntelligence * Balance.Balance.MagicalDamagePerIntelligence + BonusMagicDamage;
	}

	int32 GetMagicResist(const UCombatBalanceData& Balance) const
	{
		const int32 TotalIntelligence = Intelligence + BonusIntelligence;
		return BaseMagicResist + TotalIntelligence * Balance.Balance.MagicalResistPerIntelligence + BonusMagicResist;
	}

	int32 GetPureDamage() const
	{
		return BasePureDamage + BonusPureDamage;
	}
	
	bool IsAlive() const { return Hp > 0;}

	void ClampHp(int32 MaxHp)
	{
		Hp = FMath::Clamp(Hp, 0, MaxHp);
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUnitDied, AActor*, Unit);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHpChanged, int32, NewHp, int32, MaxHp);

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class UCombatUnitComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	FUnitStats Stats;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool bIsPlayerSide = true;

	UPROPERTY(BlueprintAssignable)
	FOnUnitDied OnDied;

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	TObjectPtr<UCombatBalanceData> BalanceData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimMontage* AttackMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimSequenceBase* AttackAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimSequenceBase* IdleAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Attack")
	EAttackRange AttackRange = EAttackRange::Melee;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimMontage* HitMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimSequenceBase* HitAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimSequenceBase* DeathAnimation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	UAnimMontage* DeathMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TObjectPtr<USoundBase> SFX_Hit = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TObjectPtr<USoundBase> SFX_Death = nullptr;

	UPROPERTY(BlueprintAssignable, Category="Combat")
	FOnHpChanged OnHpChanged;

	UFUNCTION(BlueprintPure, Category="Combat")
	int32 GetMaxHp() const
	{
		return Stats.GetMaxHp(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat")
	float GetHpPercent() const
	{
		const int32 MaxHp = GetMaxHp();
		return MaxHp > 0 ? (float)Stats.Hp / (float)MaxHp : 0.0f;
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetHp() const
	{
		return Stats.Hp;
	}
	
	UFUNCTION(BlueprintPure, Category="Combat|UI")
	bool IsAlive() const
	{
		return Stats.IsAlive();
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	bool IsPlayerSide() const
	{
		return bIsPlayerSide;
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetArmor() const
	{
		return Stats.GetArmor(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	float GetEvasionChance() const
	{
		return Stats.GetEvasionChance(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetPhysicalDamage() const
	{
		return Stats.GetPhysicalDamage(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetMagicDamage() const
	{
		return Stats.GetMagicDamage(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetPureDamage() const
	{
		return Stats.GetPureDamage();
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetMagicResist() const
	{
		return Stats.GetMagicResist(*BalanceData);
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetTotalStrength() const
	{
		return Stats.Strength + Stats.BonusStrength;
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetTotalAgility() const
	{
		return Stats.Agility + Stats.BonusAgility;
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	int32 GetTotalIntelligence() const
	{
		return Stats.Intelligence + Stats.BonusIntelligence;
	}

	UFUNCTION(BlueprintPure, Category="Combat|UI")
	UInventoryComponent* GetInventory() const
	{
		return GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr;
	}
	
	UFUNCTION(BlueprintCallable)
	FAttackDamageResult ApplyDamage(const FAttackDamage& InDamage)
	{
		FAttackDamageResult Res;
		Res.RawPhysical = InDamage.Physical;
		Res.RawMagical = InDamage.Magical;
		Res.RawPure = InDamage.Pure;

		if (!Stats.IsAlive()) return Res;

		int32 PhysicalDealt = 0;
		if (InDamage.Physical > 0)
		{
			const float Roll = FMath::FRandRange(0.0f,100.0f);
			if (Roll < Stats.GetEvasionChance(*BalanceData))
			{
				Res.bPhysicalDodged=true;
				PhysicalDealt = 0;
			}
			else
			{
				const int32 Reduced = FMath::Max(1,InDamage.Physical - Stats.GetArmor(*BalanceData));
				PhysicalDealt = Reduced;
			}
		}
		Res.DealtPhysical = PhysicalDealt;

		int32 MagicalDealt = 0;
		if (InDamage.Magical > 0)
		{
			const int32 Reduced = FMath::Max(0, InDamage.Magical - Stats.GetMagicResist(*BalanceData));
			MagicalDealt = Reduced;
		}
		Res.DealtMagical = MagicalDealt;

		int32 PureDealt = FMath::Max(0, InDamage.Pure);
		Res.DealtPure = PureDealt;

		const int32 Total = PhysicalDealt + MagicalDealt + PureDealt;
		Res.DealtTotal = Total;

		if (Total > 0)
		{
			Stats.Hp = FMath::Max(0, Stats.Hp - Total);
			BroadcastHpChanged();
			if (Stats.Hp > 0)
			{
				USoundPlayer::Play2D(this,SFX_Hit);
			}
			else
			{
				USoundPlayer::Play2D(this,SFX_Death);
				OnDied.Broadcast(GetOwner());
			}
		}

		return Res;
	}

	UFUNCTION(BlueprintCallable)
	FAttackDamage MakeAttackDamage() const
	{
		FAttackDamage Damage;
		Damage.Physical = Stats.GetPhysicalDamage(*BalanceData);
		Damage.Magical = Stats.GetMagicDamage(*BalanceData);
		Damage.Pure = Stats.GetPureDamage();
		return Damage;
	}

	UFUNCTION(BlueprintCallable)
	void RecalcHp()
	{
		const int32 MaxHp = Stats.GetMaxHp(*BalanceData);
		Stats.ClampHp(MaxHp);
		BroadcastHpChanged();
	}

protected:
	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		RecalcHp();
		BroadcastHpChanged();
	}

private:
	void BroadcastHpChanged()
	{
		OnHpChanged.Broadcast(Stats.Hp, GetMaxHp());
	}
};
