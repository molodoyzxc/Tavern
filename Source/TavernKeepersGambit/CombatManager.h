// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CombatUnitComponent.h"
#include "GameFramework/Actor.h"
#include "CombatManager.generated.h"

class ADungeonManager;

UENUM()
enum class ECombatState : uint8
{
	Idle,
	PlayerTurn_SelectUnit,
	PlayerTurn_SelectTarget,
	EnemyTurn,
	Victory,
	Defeat,
	PlayerAnimating,
};

UCLASS()
class ACombatManager : public AActor
{
	GENERATED_BODY()
public:
	ACombatManager();

	void InitCombat(const TArray<AActor*>& PlayerUnits, const TArray<AActor*>& EnemyUnits);
	bool IsInCombat() const
	{
		return State != ECombatState::Idle && State != ECombatState::Victory && State != ECombatState::Defeat;
	}

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatFinished, bool, bPlayerWon);
	
	UPROPERTY(BlueprintAssignable)
	FOnCombatFinished OnCombatFinished;

	UFUNCTION(BlueprintCallable)
	void ForceFinishCombat(bool bPlayerWon);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TObjectPtr<USoundBase> SFX_Attack = nullptr;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatAttackerChanged, AActor*, Attacker);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatTargetChanged, AActor*, Target);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCombatSelectionsCleared);

	UFUNCTION(BlueprintCallable, Category="Combat|Input")
	void HandleRightClickSelection(AActor* ClickedActor);

	UFUNCTION(BlueprintCallable, Category="Combat|Input")
	void ClearMouseSelections();

	UPROPERTY(BlueprintAssignable, Category="Combat|Selection")
	FOnCombatAttackerChanged OnAttackerChanged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Selection")
	FOnCombatTargetChanged OnTargetChanged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Selection")
	FOnCombatSelectionsCleared OnSelectionsCleared;

	UPROPERTY()
	TObjectPtr<AActor> SelectedAttacker = nullptr;

	UPROPERTY()
	TObjectPtr<AActor> SelectedTarget = nullptr;

	void SyncSelectionPointersAndBroadcast();

	UPROPERTY()
	TObjectPtr<ADungeonManager> OwningDungeon = nullptr;
	
protected:
	virtual void BeginPlay() override;
	void BindInput();

	void OnSelect1();
	void OnSelect2();
	void OnSelect3();
	void OnSelect4();
	void OnSelect5();
	void OnTargetLeft();
	void OnTargetRight();
	void OnConfirm();

	UFUNCTION()
	void OnUnitDied(AActor* Unit);
	
	void EnterPlayerSelectUnit();
	void EnterPlayerSelectTarget();
	void ResolvePlayerAttack();
	void ResolveEnemyTurn();
	void FinishCombat(bool bPlayerWon);

	int32 NextAliveIndex(const TArray<AActor*>& Arr, int32 From, int32 Dir) const;
	int32 FirstAliveIndex(const TArray<AActor*>& Arr) const;

	void LungeAttack(AActor* Attacker, AActor* Target, TFunction<void()> Callback);

private:
	ECombatState State = ECombatState::Idle;

	UPROPERTY()
	TArray<AActor*> Players;
	
	UPROPERTY()
	TArray<AActor*> Enemies;

	int32 CurrentPlayerIdx = 0;
	int32 CurrentEnemyTargetIdx = 0;

	bool IsAlive(const AActor* A) const;
	UCombatUnitComponent* GetUnit(AActor* A) const;

	TArray<bool> PlayerActed;
	int32 PlayersActedCount = 0;

	bool AllPlayersActed() const
	{
		return PlayersActedCount >= PlayerActed.Num() || PlayerActed.Num() == 0 || (PlayersActedCount >= Players.Num());
	}

	int32 NextUnactedAliveIndex(int32 From, int32 Dir) const;

	bool bInputLocked = false;

	TArray<int32> EnemyTurnOrder;
	int32 EnemyTurnCursor = -1;

	UFUNCTION()
	void ProcessEnemyTurnStep();

	void PlayAttackAnimation(AActor* Attacker);
	void PlayIdleAnimation(AActor* Attacker);
	void PlayHitAnimation(AActor* Attacker);
	void PlayDeathAnimation(AActor* Attacker);

	float GetAttackAnimationDuration(AActor* Attacker);
};
