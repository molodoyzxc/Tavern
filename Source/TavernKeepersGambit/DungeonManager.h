#pragma once
#include "CoreMinimal.h"
#include "CombatManager.h"
#include "DungeonFloor.h"
#include "DungeonTypes.h"
#include "RoomVisual.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "DungeonManager.generated.h"

class UTutorialWidget;

UENUM()
enum class EInventoryInputMode : uint8
{
	None,
	PickItem,
	DropItem,
};

UENUM(BlueprintType)
enum class ETutorialStep : uint8
{
	None,
	Intro,
	TreasureRoom,
	Combat,
	BossHint,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectedChanged, AActor*, Selected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRoomLootChanged);

UCLASS()
class ADungeonManager : public AActor
{
	GENERATED_BODY()
public:
	ADungeonManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon")
	bool bTutorialMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon")
	int32 LevelIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon")
	TSubclassOf<ARoomVisual> RoomVisualClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dungeon")
	ARoomVisual* RoomVisual = nullptr;

	UPROPERTY(EditAnywhere, Category="Dungeon|Spawns")
	TArray<TSubclassOf<AActor>> EnemyPool;

	UPROPERTY(EditAnywhere, Category="Dungeon|Spawns")
	TSubclassOf<AActor> BossClass;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> AliveEnemies;

	UPROPERTY(EditAnywhere, Category="Group")
	TArray<TSubclassOf<AActor>> GroupClasses;

	UPROPERTY()
	TArray<AActor*> GroupActors;

	void TeleportGroupToRoom();

	void SpawnGroupIfNeeded();
	
	UFUNCTION(BlueprintCallable)
	void Generate();

	UFUNCTION(BlueprintCallable)
	bool TryMove(EDungeonDirection Direction);

	UFUNCTION(BlueprintCallable)
	FRoomCell GetCurrentCell() const;

	UFUNCTION(BlueprintCallable)
	FRoomRuntimeState& GetCurrentState();

	UFUNCTION(BlueprintCallable)
	void MarkCleared();

	UFUNCTION(BlueprintCallable)
	bool TryEscapeCombat(FRandomStream& Rng) const;

	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root = nullptr;
	
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	USpringArmComponent* SpringArm = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	UCameraComponent* TopDownCamera = nullptr;

	UPROPERTY()
	ACombatManager* Combat = nullptr;

	UPROPERTY(EditAnywhere, Category = "Combat")
	TSubclassOf<ACombatManager> CombatManagerClass;

	UPROPERTY()
	bool bInCombat = false;

	void StartCombat();

	UFUNCTION()
	void EndCombat(bool bPlayerWon);

	UPROPERTY(EditAnywhere, Category="Items")
	TArray<TObjectPtr<UItemDefinition>> ItemPool;

	UPROPERTY()
	TSet<FName> TakeUniqueItems;

	UPROPERTY()
	TArray<TObjectPtr<AItemPickup>> SpawnedPickups;

	EInventoryInputMode InventoryInputMode = EInventoryInputMode::None;

	int32 PendingItemIndex = INDEX_NONE; // индекс предмета

	int32 PendingGroupMemberIndex = INDEX_NONE; // индекс члена группы

	int32 PendingInventorySlotIndex = INDEX_NONE; // индекс слота инвентаря

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RoomItems;

	UFUNCTION()
	void OnPickupItemKey(); // T

	UFUNCTION()
	void OnDropItemKey(); // R

	UFUNCTION()
	void OnDigit1();
	UFUNCTION()
	void OnDigit2();
	UFUNCTION()
	void OnDigit3();
	UFUNCTION()
	void OnDigit4();
	UFUNCTION()
	void OnDigit5();

	UFUNCTION()
	void OnCancelInventoryInput(); // ESC

	void HandleDigit(int32 Digit); // логика для 1-5
	void ResetInventoryInput(); // сброс режим
	// подбор предметов: T -> выбор члена группы -> выбор слота инвентаря 
	void ExecutePick();
	// сброс такой же только R
	void ExecuteDrop();

	UPROPERTY(EditDefaultsOnly, Category="Audio")
	TObjectPtr<USoundBase> SFX_PickupItem = nullptr;

	UPROPERTY(VisibleAnywhere, Category="Progress")
	bool bBossCleared = false;

	UPROPERTY(EditAnywhere, Category="Progress")
	FName NextLevelName = NAME_None;

	UFUNCTION()
	void OnNextLevel();

	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<UUserWidget> HUDClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> HUDWidget = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="UI")
	TObjectPtr<AActor> SelectedActor = nullptr;

	UPROPERTY(BlueprintAssignable, Category="UI")
	FOnSelectedChanged OnSelectedChanged;

	UFUNCTION(BlueprintCallable, Category="UI")
	void SetSelectedActor(AActor* NewSelected);

	UFUNCTION(BlueprintPure, Category="UI")
	AActor* GetSelectedActor() const {return SelectedActor;}

	UFUNCTION(BlueprintPure, Category="UI")
	UCombatUnitComponent* GetSelectedCombatUnit() const;

	UFUNCTION(BlueprintPure, Category="UI")
	UInventoryComponent* GetSelectedInventory() const;

	UFUNCTION()
	void OnLeftClick();

	UPROPERTY(EditAnywhere, Category="Items")
	bool bSpawnWorldItemPickups = false;

	UPROPERTY(EditAnywhere, Category="Items")
	int32 RoomLootCapacity = 25;

	UPROPERTY(BlueprintAssignable, Category="Items")
	FOnRoomLootChanged OnRoomLootChanged;

	UFUNCTION(BlueprintPure, Category="Items")
	TArray<UItemDefinition*> GetCurrentRoomLoot() const;

	UFUNCTION(BlueprintCallable, Category="Items")
	bool TryPickupRoomLootAt(int32 LootIndex);

	UFUNCTION(BlueprintCallable, Category="Items")
	bool TryDropSelectedItemAt(int32 SlotIndex);

	UFUNCTION()
	void OnRightClick();

	UFUNCTION()
	void OnCancelCombatSelection();

	UFUNCTION(BlueprintCallable, Category="Combat")
	class ACombatManager* GetCombatManager() const
	{
		return Combat;
	}

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatManagerReady, ACombatManager*, CombatManager);

	UPROPERTY(BlueprintAssignable, Category="Combat")
	FOnCombatManagerReady OnCombatManagerReady;

	UPROPERTY()
	TObjectPtr<UUserWidget> TutorialWidget = nullptr;

	UPROPERTY(EditAnywhere, Category="UI|Tutorial")
	TSubclassOf<UTutorialWidget> TutorialWidgetClass;

	UFUNCTION(BlueprintCallable)
	void ShowTutorialStep(ETutorialStep Step);

	UFUNCTION(BlueprintCallable)
	void ForceShowTutorialStep(ETutorialStep Step);

	UFUNCTION(BlueprintCallable)
	void CloseCurrentTutorial();

	UFUNCTION(BlueprintCallable, Category="Minimap")
	TArray<FMinimapRoom> GetMinimapRooms() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Minimap")
	TSubclassOf<class UUserWidget> MinimapWidgetClass;

	UPROPERTY()
	UUserWidget* MinimapWidget;

	UPROPERTY(EditAnywhere, Category="Audio")
	USoundBase* DungeonMusic = nullptr;

	UPROPERTY(EditAnywhere, Category="Audio")
	float DungeonMusicVolume = 0.5f;

	UPROPERTY()
	UAudioComponent* DungeonMusicComponent = nullptr;
	
protected:
	virtual void BeginPlay() override;
	
private:
	UPROPERTY()
	UDungeonFloor* Floor = nullptr;

	FRandomStream Rng;

	void RebuildVisual();
	FIntPoint StepTo(const FIntPoint& From, EDungeonDirection D) const;

	UFUNCTION()
	void HandleDoorClicked(EDungeonDirection Direction);

	FTimerHandle PawnTeleportTimer;

	UFUNCTION()
	void EnsurePawnInRoom();

	void BindInputOnce();
	bool bInputBound = false;
	
	UFUNCTION()
	void OnMoveUp() {TryMove(EDungeonDirection::Up);}
	UFUNCTION()
	void OnMoveDown() {TryMove(EDungeonDirection::Down);}
	UFUNCTION()
	void OnMoveLeft() {TryMove(EDungeonDirection::Left);}
	UFUNCTION()
	void OnMoveRight() {TryMove(EDungeonDirection::Right);}
	UFUNCTION()
	void OnMarkCleared();

	FIntPoint CombatRoom = FIntPoint(-1,-1);

	UInventoryComponent* GetInventoryForGroupMember(int32 GroupMemberIndex) const;

	ETutorialStep CurrentTutorialStep = ETutorialStep::None;
};
