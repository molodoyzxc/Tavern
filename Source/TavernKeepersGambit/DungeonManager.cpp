#include "DungeonManager.h"

#include "SoundPlayer.h"
#include "TavernGameInstance.h"
#include "TutorialWidget.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

const TArray<FVector> Offsets =
{
	FVector(0, 0, 0),
	FVector(60, -80, 0),
	FVector(60, +80, 0),
	FVector(120, 0, 0),
};

ADungeonManager::ADungeonManager()
{
	Root = CreateDefaultSubobject<USceneComponent>("Root");
	SetRootComponent(Root);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>("SpringArm");
	SpringArm->SetupAttachment(Root);
	SpringArm->TargetArmLength = 1200.0f;
	SpringArm->SetRelativeRotation(FRotator(-45.0f, 90.0f, 0.0f));
	SpringArm->bDoCollisionTest = false;
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bInheritYaw = false;

	TopDownCamera = CreateDefaultSubobject<UCameraComponent>("TopDownCamera");
	TopDownCamera->SetupAttachment(SpringArm);

	PrimaryActorTick.bCanEverTick = false;
}

void ADungeonManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGI_TavernGameInstance* GI = GetGameInstance<UGI_TavernGameInstance>())
	{
		bTutorialMode = GI->bTutorialMode;
	}
	
	if (DungeonMusic)
	{
		DungeonMusicComponent = UGameplayStatics::SpawnSound2D(
			GetWorld(),
			DungeonMusic,
			DungeonMusicVolume,
			1.0f,
			0.0f,
			nullptr,
			true
			);
	}
	
	Floor = NewObject<UDungeonFloor>(this);
	Generate();
	SpawnGroupIfNeeded();
	TeleportGroupToRoom();

	if (GroupActors.Num() > 0 && !SelectedActor)
	{
		SetSelectedActor(GroupActors[0]);
	}

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetViewTarget(this);

		PC->bShowMouseCursor = true;
		PC->bEnableClickEvents = true;
		PC->bEnableMouseOverEvents = true;

		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);

		BindInputOnce();

		if (HUDClass && !HUDWidget)
		{
			HUDWidget = CreateWidget<UUserWidget>(PC, HUDClass);
			if (HUDWidget)
			{
				HUDWidget->AddToViewport();
			}
		}

		if (bTutorialMode && TutorialWidgetClass)
		{
			TutorialWidget = CreateWidget<UTutorialWidget>(GetWorld()->GetFirstPlayerController(), TutorialWidgetClass);
			if (TutorialWidget)
			{
				TutorialWidget->AddToViewport(15);
				ForceShowTutorialStep(ETutorialStep::Intro);
			}
		}
	}

	if (MinimapWidgetClass)
	{
		MinimapWidget = CreateWidget<UUserWidget>(GetWorld(), MinimapWidgetClass);

		if (MinimapWidget)
		{
			MinimapWidget->AddToViewport();
		}
	}
}

void ADungeonManager::EnsurePawnInRoom()
{
	if (!RoomVisual || !RoomVisual->PlayerSpawn) return;

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* P = PC->GetPawn())
		{
			P->SetActorTransform(RoomVisual->PlayerSpawn->GetComponentTransform(), false, nullptr,
			                     ETeleportType::TeleportPhysics);

			GetWorld()->GetTimerManager().ClearTimer(PawnTeleportTimer);
		}
	}
}

void ADungeonManager::Generate()
{
	if (!Floor) return;

	if (bTutorialMode)
	{
		Floor->GenerateTutorial();

		const FIntPoint ItemPoint(4, 5);
		Floor->States[ItemPoint.X][ItemPoint.Y].PendingItemSpawns.Reset();
		if (ItemPool.Num() > 0)
		{
			Floor->States[ItemPoint.X][ItemPoint.Y].PendingItemSpawns.Add(ItemPool[0]);
		}
	}
	else
	{
		Floor->GenerateRandom(LevelIndex, Rng);
	}

	if (!RoomVisual && RoomVisualClass)
	{
		FActorSpawnParameters P;
		P.Owner = this;
		RoomVisual = GetWorld()->SpawnActor<ARoomVisual>(RoomVisualClass, GetActorTransform(), P);
		if (RoomVisual)
		{
			RoomVisual->OnDoorClicked.AddDynamic(this, &ADungeonManager::HandleDoorClicked);
		}
	}

	if (RoomVisual && Floor)
	{
		const int32 NumVariants = RoomVisual->DecorVariants.Num();
		if (NumVariants > 0)
		{
			for (int32 x = 0; x < UDungeonFloor::GridSize; ++x)
			{
				for (int32 y = 0; y < UDungeonFloor::GridSize; ++y)
				{
					if (Floor->Cells[x][y].RoomType == ERoomType::Empty) continue;

					auto& S = Floor->States[x][y];
					if (S.DecorVariantIndex < 0)
					{
						S.DecorVariantIndex = Rng.RandRange(0, NumVariants - 1);
					}
				}
			}
		}
	}

	RebuildVisual();
}

FRoomCell ADungeonManager::GetCurrentCell() const
{
	return Floor->Cells[Floor->Cursor.X][Floor->Cursor.Y];
}

FRoomRuntimeState& ADungeonManager::GetCurrentState()
{
	return Floor->States[Floor->Cursor.X][Floor->Cursor.Y];
}

static AActor* SpawnActorSafe(UWorld* World, TSubclassOf<AActor> Cls, const FTransform& Xform, AActor* Owner)
{
	if (!World || !*Cls) return nullptr;
	FActorSpawnParameters P;
	P.Owner = Owner;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	return World->SpawnActor<AActor>(Cls, Xform, P);
}

void ADungeonManager::RebuildVisual()
{
	if (!RoomVisual) return;

	for (AItemPickup* Pickup : SpawnedPickups)
	{
		if (Pickup)
		{
			Pickup->Destroy();
		}
	}
	SpawnedPickups.Reset();

	auto& State = GetCurrentState();
	const auto Cell = GetCurrentCell();

	if (State.DecorVariantIndex < 0 && RoomVisual->DecorVariants.Num() > 0)
	{
		State.DecorVariantIndex = Rng.RandRange(0, RoomVisual->DecorVariants.Num() - 1);
	}

	RoomVisual->BuildRoom(Cell, State.DecorVariantIndex);

	EnsurePawnInRoom();

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		APawn* CurrentPawn = PC->GetPawn();
		if (CurrentPawn && RoomVisual->PlayerSpawn)
		{
			CurrentPawn->SetActorTransform(RoomVisual->PlayerSpawn->GetComponentTransform(), false, nullptr,
			                               ETeleportType::TeleportPhysics);
		}
	}

	if (bSpawnWorldItemPickups && State.PendingItemSpawns.Num() > 0)
	{
		TArray<USceneComponent*> Points;
		RoomVisual->GetItemSpawnPoints(Points);

		const int32 Count = FMath::Min(State.PendingItemSpawns.Num(), Points.Num());
		for (int32 i = 0; i < Count; ++i)
		{
			if (!Points[i] || !State.PendingItemSpawns[i]) continue;

			FActorSpawnParameters P;
			P.Owner = this;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			AItemPickup* Pickup = GetWorld()->SpawnActor<AItemPickup>(AItemPickup::StaticClass(),
			                                                          Points[i]->GetComponentTransform(), P);
			if (Pickup)
			{
				Pickup->SetDefinition(State.PendingItemSpawns[i]);
				SpawnedPickups.Add(Pickup);
			}
		}
	}

	if (!State.bVisited)
	{
		State.bVisited = true;

		if (Cell.RoomType == ERoomType::Enemy)
		{
			AliveEnemies.Reset();

			TArray<USceneComponent*> Points;
			RoomVisual->GetEnemySpawnPoints(Points);

			const int32 Count = FMath::Min(Points.Num(), EnemyPool.Num());
			for (int32 i = 0; i < Count; ++i)
			{
				if (!Points[i]) continue;
				if (!EnemyPool[i]) continue;
				AActor* E = SpawnActorSafe(GetWorld(), EnemyPool[i], Points[i]->GetComponentTransform(), this);
				if (E)
				{
					AliveEnemies.Add(E);

					if (ACharacter* C = Cast<ACharacter>(E))
					{
						C->AutoPossessPlayer = EAutoReceiveInput::Disabled;
						C->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
					}
				}
			}
		}
		else if (Cell.RoomType == ERoomType::Boss && BossClass)
		{
			AliveEnemies.Reset();
			TArray<USceneComponent*> Points;
			RoomVisual->GetBossSpawnPoint(Points);
			USceneComponent* BossPoint = Points.Num() > 0 ? Points[0] : RoomVisual->PlayerSpawn;
			if (BossPoint)
			{
				AActor* B = SpawnActorSafe(GetWorld(), BossClass, BossPoint->GetComponentTransform(), this);
				if (B) AliveEnemies.Add(B);
			}
		}

		if (Cell.RoomType == ERoomType::Enemy || Cell.RoomType == ERoomType::Boss)
		{
			StartCombat();
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("GroupClasses.Num=%d"), GroupClasses.Num());
	UE_LOG(LogTemp, Warning, TEXT("GroupActors.Num=%d"), GroupActors.Num());
	SpawnGroupIfNeeded();
	TeleportGroupToRoom();

	OnRoomLootChanged.Broadcast();
}

bool ADungeonManager::TryMove(EDungeonDirection Direction)
{
	if (bTutorialMode)
	{
		auto& State = GetCurrentState();

		if (State.PendingItemSpawns.Num() > 0)
		{
			if (Direction == EDungeonDirection::Up)
			{
				return false;
			}
		}
	}
	
	if (bInCombat)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MOVE] blocked: bInCombat"));
		return false;
	}

	const FIntPoint From = Floor->Cursor;
	const FIntPoint To = StepTo(From, Direction);
	const FRoomCell Cur = GetCurrentCell();
	auto& CurState = GetCurrentState();

	if ((Cur.RoomType == ERoomType::Enemy || Cur.RoomType == ERoomType::Boss) && !CurState.bCleared)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MOVE] blocked: room not cleared (%d,%d) type=%d bCleared=%d"),
		       From.X, From.Y, (int)Cur.RoomType, (int)CurState.bCleared);
		return false;
	}

	if (!Floor->CanMove(From, To))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MOVE] blocked: no door from (%d,%d) to (%d,%d)"),
		       From.X, From.Y, To.X, To.Y);
		return false;
	}

	if ((Cur.RoomType == ERoomType::Enemy || Cur.RoomType == ERoomType::Boss) && CurState.bCleared)
	{
		for (AActor* Enemy : AliveEnemies)
		{
			if (IsValid(Enemy))
			{
				Enemy->Destroy();
			}
		}
		AliveEnemies.Reset();
		CombatRoom = FIntPoint(-1, -1);
	}

	Floor->Cursor = To;
	UE_LOG(LogTemp, Log, TEXT("[MOVE] OK: (%d,%d) -> (%d,%d)"), From.X, From.Y, To.X, To.Y);
	RebuildVisual();
	if (bTutorialMode && GetCurrentState().PendingItemSpawns.Num() > 0)
	{
		ShowTutorialStep(ETutorialStep::TreasureRoom);
	}
	return true;
}


FIntPoint ADungeonManager::StepTo(const FIntPoint& From, EDungeonDirection D) const
{
	switch (D)
	{
	case EDungeonDirection::Up: return FIntPoint(From.X, From.Y - 1);
	case EDungeonDirection::Down: return FIntPoint(From.X, From.Y + 1);
	case EDungeonDirection::Left: return FIntPoint(From.X - 1, From.Y);
	case EDungeonDirection::Right: return FIntPoint(From.X + 1, From.Y);
	}
	return From;
}

void ADungeonManager::MarkCleared()
{
	auto& State = GetCurrentState();
	if (State.bCleared) return;
	State.bCleared = true;

	const auto Cell = GetCurrentCell();
	if (Cell.RoomType == ERoomType::Boss)
	{
		bBossCleared = true;
	}
}

bool ADungeonManager::TryEscapeCombat(FRandomStream& InRng) const
{
	return InRng.RandRange(0, 99) < 5;
}

void ADungeonManager::HandleDoorClicked(EDungeonDirection Direction)
{
	(void)TryMove(Direction);
}

void ADungeonManager::BindInputOnce()
{
	if (bInputBound) return;

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		EnableInput(PC);
		if (InputComponent)
		{
			// мувмент
			InputComponent->BindKey(EKeys::Up, IE_Pressed, this, &ADungeonManager::OnMoveUp);
			InputComponent->BindKey(EKeys::Down, IE_Pressed, this, &ADungeonManager::OnMoveDown);
			InputComponent->BindKey(EKeys::Left, IE_Pressed, this, &ADungeonManager::OnMoveLeft);
			InputComponent->BindKey(EKeys::Right, IE_Pressed, this, &ADungeonManager::OnMoveRight);

			// очистить комнату от врагов
			InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ADungeonManager::OnMarkCleared);

			// инвентарь
			InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ADungeonManager::OnPickupItemKey);
			InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADungeonManager::OnDropItemKey);

			InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADungeonManager::OnDigit1);
			InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ADungeonManager::OnDigit2);
			InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ADungeonManager::OnDigit3);
			InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ADungeonManager::OnDigit4);
			InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ADungeonManager::OnDigit5);

			InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADungeonManager::OnCancelInventoryInput);

			InputComponent->BindKey(EKeys::N, IE_Pressed, this, &ADungeonManager::OnNextLevel);

			InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ADungeonManager::OnLeftClick);
			InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ADungeonManager::OnRightClick);
			InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ADungeonManager::OnCancelCombatSelection);

			bInputBound = true;
			UE_LOG(LogTemp, Log, TEXT("[INVENTORY] BindInputOnce executed"));
		}
	}
}

void ADungeonManager::OnMarkCleared()
{
	if (bInCombat && Combat && Combat->IsInCombat())
	{
		Combat->ForceFinishCombat(true);
	}
	else
	{
		MarkCleared();
	}
}

void ADungeonManager::TeleportGroupToRoom()
{
	if (!RoomVisual) return;

	TArray<USceneComponent*> Slots;
	RoomVisual->GetGroupSpawnPoints(Slots);

	const int32 Count = FMath::Min(GroupActors.Num(), Slots.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		if (!IsValid(GroupActors[i]) || !Slots[i]) continue;
		GroupActors[i]->SetActorTransform(Slots[i]->GetComponentTransform(), false, nullptr,
		                                  ETeleportType::TeleportPhysics);
	}
}

void ADungeonManager::SpawnGroupIfNeeded()
{
	if (!RoomVisual)
	{
		UE_LOG(LogTemp, Error, TEXT("[Group] RoomVisual is NULL"));
		return;
	}
	if (GroupActors.Num() > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[Group] Already spawned: %d"), GroupActors.Num());
		return;
	}

	TArray<USceneComponent*> Slots;
	RoomVisual->GetGroupSpawnPoints(Slots);
	UE_LOG(LogTemp, Log, TEXT("[Group] Slots=%d, GroupClasses=%d"), Slots.Num(), GroupClasses.Num());

	const int32 Count = FMath::Min(Slots.Num(), GroupClasses.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		const TSubclassOf<AActor> Cls = GroupClasses[i];
		USceneComponent* Slot = Slots[i];

		UE_LOG(LogTemp, Log, TEXT("[Group] #%d: Cls=%s Slot=%s Loc=%s"),
		       i,
		       *GetNameSafe(*Cls),
		       *GetNameSafe(Slot),
		       Slot ? *Slot->GetComponentLocation().ToString() : TEXT("NULL"));

		if (!*Cls)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Group] #%d: Class is NULL"), i);
			continue;
		}
		if (!Slot)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Group] #%d: Slot is NULL"), i);
			continue;
		}

		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AActor* NewGuy = GetWorld() ? GetWorld()->SpawnActor<AActor>(Cls, Slot->GetComponentTransform(), P) : nullptr;
		if (!NewGuy)
		{
			UE_LOG(LogTemp, Error, TEXT("[Group] #%d: SpawnActor FAILED for %s"), i, *GetNameSafe(*Cls));
			continue;
		}

		if (ACharacter* C = Cast<ACharacter>(NewGuy))
		{
			C->AutoPossessPlayer = EAutoReceiveInput::Disabled;
			C->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
		}

		GroupActors.Add(NewGuy);
		UE_LOG(LogTemp, Log, TEXT("[Group] #%d: Spawned %s at %s"), i, *NewGuy->GetName(),
		       *NewGuy->GetActorLocation().ToString());
	}

	UE_LOG(LogTemp, Log, TEXT("[Group] Result: GroupActors=%d"), GroupActors.Num());
}

void ADungeonManager::StartCombat()
{
	if (bInCombat || !RoomVisual) return;
	if (Combat && Combat->IsInCombat()) return;

	CombatRoom = Floor ? Floor->Cursor : FIntPoint(-1, -1);

	if (!Combat && CombatManagerClass)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		Combat = GetWorld()->SpawnActor<ACombatManager>(CombatManagerClass, RoomVisual->GetActorTransform(),
		                                                SpawnParameters);
		if (Combat)
		{
			Combat->OwningDungeon = this;
			OnCombatManagerReady.Broadcast(Combat);
		}
		else
		{
			return;
		}
		Combat->OnCombatFinished.AddDynamic(this, &ADungeonManager::EndCombat);
	}

	TArray<AActor*> EnemiesNow = AliveEnemies;
	TArray<AActor*> PlayersNow = GroupActors;

	if (Combat)
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			Combat->EnableInput(PC);
		}

		Combat->InitCombat(PlayersNow, EnemiesNow);
		bInCombat = true;
		if (bTutorialMode) ShowTutorialStep(ETutorialStep::Combat);
	}
}

void ADungeonManager::EndCombat(bool bPlayerWon)
{
	bInCombat = false;

	if (bPlayerWon)
	{
		// КД предметов
		for (AActor* Member : GroupActors)
		{
			if (UInventoryComponent* Inventory = Member->FindComponentByClass<UInventoryComponent>())
			{
				Inventory->ReduceCooldownsAfterClearedRoom();
			}
		}

		if (Floor && Floor->IsInside(CombatRoom))
		{
			Floor->States[CombatRoom.X][CombatRoom.Y].bCleared = true;
			Floor->States[CombatRoom.X][CombatRoom.Y].bVisited = true;
		}

		RebuildVisual();

		const auto Cell = GetCurrentCell();
		if (Cell.RoomType == ERoomType::Boss)
		{
			bBossCleared = true;
		}
	}
	else
	{
		UGameplayStatics::OpenLevel(this, "Tavern");
	}

	if (bPlayerWon && bBossCleared)
	{
		if (bTutorialMode) ShowTutorialStep(ETutorialStep::BossHint);
	}

	CombatRoom = FIntPoint(-1, -1);
}

void ADungeonManager::OnPickupItemKey()
{
	if (bInCombat)
	{
		return;
	}

	if (InventoryInputMode != EInventoryInputMode::None) return;

	RoomItems.Empty();
	SpawnedPickups.RemoveAll([](const AItemPickup* P) { return !IsValid(P); });

	for (AItemPickup* P : SpawnedPickups)
	{
		if (IsValid(P)) RoomItems.Add(P);
	}

	if (RoomItems.Num() == 0)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[INVENTORY] RoomItems (current room) count = %d"), RoomItems.Num());

	InventoryInputMode = EInventoryInputMode::PickItem;
	PendingItemIndex = 0;
	PendingGroupMemberIndex = INDEX_NONE;
	PendingInventorySlotIndex = INDEX_NONE;
}

void ADungeonManager::OnDropItemKey()
{
	if (bInCombat)
	{
		return;
	}

	if (InventoryInputMode != EInventoryInputMode::None) return;

	InventoryInputMode = EInventoryInputMode::DropItem;
	PendingItemIndex = INDEX_NONE;
	PendingGroupMemberIndex = INDEX_NONE;
	PendingInventorySlotIndex = INDEX_NONE;
}


void ADungeonManager::OnDigit1()
{
	HandleDigit(1);
}

void ADungeonManager::OnDigit2()
{
	HandleDigit(2);
}

void ADungeonManager::OnDigit3()
{
	HandleDigit(3);
}

void ADungeonManager::OnDigit4()
{
	HandleDigit(4);
}

void ADungeonManager::OnDigit5()
{
	HandleDigit(5);
}

void ADungeonManager::OnNextLevel()
{
	if (bBossCleared)
	{
		UGameplayStatics::OpenLevel(this, "Tavern");
	}
}

void ADungeonManager::OnCancelInventoryInput()
{
	ResetInventoryInput();
}

void ADungeonManager::HandleDigit(int32 Digit)
{
	if (Digit < 1 || Digit > 5) return;
	const int32 Index = Digit - 1;

	switch (InventoryInputMode)
	{
	case EInventoryInputMode::PickItem:
		if (PendingGroupMemberIndex == INDEX_NONE)
		{
			PendingGroupMemberIndex = Index;
		}
		else if (PendingInventorySlotIndex == INDEX_NONE)
		{
			PendingInventorySlotIndex = Index;
			UE_LOG(LogTemp, Log, TEXT("[INVENTORY] Digit %d mode=%d member=%d slot=%d"), Digit,
			       (int32)InventoryInputMode, PendingGroupMemberIndex, PendingInventorySlotIndex);
			ExecutePick();
		}
		break;

	case EInventoryInputMode::DropItem:
		if (PendingGroupMemberIndex == INDEX_NONE)
		{
			PendingGroupMemberIndex = Index;
		}
		else if (PendingInventorySlotIndex == INDEX_NONE)
		{
			PendingInventorySlotIndex = Index;
			ExecuteDrop();
		}
		break;

	default:
		if (GroupActors.IsValidIndex(Index) && IsValid(GroupActors[Index]))
		{
			SetSelectedActor(GroupActors[Index]);
		}

		break;
	}
}


void ADungeonManager::ResetInventoryInput()
{
	UE_LOG(LogTemp, Log, TEXT("[INVENTORY] ResetInventoryInput called"));
	InventoryInputMode = EInventoryInputMode::None;
	PendingItemIndex = INDEX_NONE;
	PendingGroupMemberIndex = INDEX_NONE;
	PendingInventorySlotIndex = INDEX_NONE;
}

UInventoryComponent* ADungeonManager::GetInventoryForGroupMember(int32 GroupMemberIndex) const
{
	if (!GroupActors.IsValidIndex(GroupMemberIndex))
	{
		return nullptr;
	}

	AActor* GroupMember = GroupActors[GroupMemberIndex];
	if (!GroupMember)
	{
		return nullptr;
	}

	return GroupMember->FindComponentByClass<UInventoryComponent>();
}

void ADungeonManager::ExecutePick()
{
	UE_LOG(LogTemp, Log, TEXT("[INVENTORY] Execute pick called"));

	if (!RoomItems.IsValidIndex(PendingItemIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("[INVENTORY] Invalid PendingItemIndex=%d RoomItems=%d"), PendingItemIndex,
		       RoomItems.Num());
		ResetInventoryInput();
		return;
	}

	AItemPickup* Pickup = Cast<AItemPickup>(RoomItems[PendingItemIndex]);
	if (!Pickup)
	{
		UE_LOG(LogTemp, Warning, TEXT("[INVENTORY] RoomItems[%d] is not AItemPickup"), PendingItemIndex);
		ResetInventoryInput();
		return;
	}

	if (!GroupActors.IsValidIndex(PendingGroupMemberIndex) || !GroupActors[PendingGroupMemberIndex])
	{
		UE_LOG(LogTemp, Warning, TEXT("[INVENTORY] Invalid group member index=%d"), PendingGroupMemberIndex);
		ResetInventoryInput();
		return;
	}

	AActor* Target = GroupActors[PendingGroupMemberIndex];

	UItemDefinition* PickedDef = Pickup->Def;

	Pickup->PickupBy(Target);

	if (!IsValid(Pickup))
	{
		RoomItems.RemoveSingle(Pickup);
		SpawnedPickups.RemoveSingle(Pickup);

		if (PickedDef)
		{
			auto& State = GetCurrentState();
			State.PendingItemSpawns.RemoveSingle(PickedDef);
		}

		USoundPlayer::Play2D(this, SFX_PickupItem);

		UE_LOG(LogTemp, Log, TEXT("[INVENTORY] Pick executed: removed from room state"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[INVENTORY] Pick failed (inventory full / unique / etc)"));
	}

	ResetInventoryInput();
}

void ADungeonManager::ExecuteDrop()
{
	UInventoryComponent* Inventory = GetInventoryForGroupMember(PendingGroupMemberIndex);
	if (!Inventory)
	{
		ResetInventoryInput();
		return;
	}

	const int32 Index = PendingInventorySlotIndex;
	if (!Inventory->Items.IsValidIndex(Index))
	{
		ResetInventoryInput();
		return;
	}

	UItemInstance* Instance = Inventory->Items[Index];
	if (!Instance || !Instance->Definition)
	{
		ResetInventoryInput();
		return;
	}

	UItemDefinition* Definition = Instance->Definition;

	Inventory->DropItemAt(Index);

	if (Definition)
	{
		auto& State = GetCurrentState();
		State.PendingItemSpawns.Add(Definition);
		RebuildVisual();
	}

	ResetInventoryInput();
}

void ADungeonManager::SetSelectedActor(AActor* NewSelected)
{
	if (!IsValid(NewSelected))
	{
		NewSelected = nullptr;
	}

	if (SelectedActor == NewSelected) return;

	SelectedActor = NewSelected;
	OnSelectedChanged.Broadcast(SelectedActor);
	UE_LOG(LogTemp, Log, TEXT("[UI] SelectedActor = %s"), *GetNameSafe(SelectedActor));
}

UCombatUnitComponent* ADungeonManager::GetSelectedCombatUnit() const
{
	return SelectedActor ? SelectedActor->FindComponentByClass<UCombatUnitComponent>() : nullptr;
}

UInventoryComponent* ADungeonManager::GetSelectedInventory() const
{
	return SelectedActor ? SelectedActor->FindComponentByClass<UInventoryComponent>() : nullptr;
}

void ADungeonManager::OnLeftClick()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC) return;

	FHitResult Hit;
	if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
	{
		UE_LOG(LogTemp, Warning, TEXT("[UI] Hit: %s Comp: %s"), *GetNameSafe(Hit.GetActor()),
		       *GetNameSafe(Hit.GetComponent()));

		AActor* HitActor = Hit.GetActor();
		if (!HitActor) return;

		if (HitActor->FindComponentByClass<UCombatUnitComponent>())
		{
			if (bInCombat && Combat && Combat->IsInCombat())
			{
				Combat->ClearMouseSelections();
			}

			SetSelectedActor(HitActor);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[UI] No hit result"));
	}
}

void ADungeonManager::OnRightClick()
{
	if (!(bInCombat && Combat && Combat->IsInCombat())) return;

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC) return;

	FHitResult Hit;
	if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor) return;

		if (HitActor->FindComponentByClass<UCombatUnitComponent>())
		{
			Combat->HandleRightClickSelection(HitActor);
		}
	}
}

void ADungeonManager::OnCancelCombatSelection()
{
	if (bInCombat && Combat && Combat->IsInCombat())
	{
		Combat->ClearMouseSelections();
	}
}

TArray<UItemDefinition*> ADungeonManager::GetCurrentRoomLoot() const
{
	ADungeonManager* Self = const_cast<ADungeonManager*>(this);
	auto& State = Self->GetCurrentState();
	return State.PendingItemSpawns;
}

bool ADungeonManager::TryPickupRoomLootAt(int32 LootIndex)
{
	if (bInCombat)
	{
		return false;
	}

	if (!IsValid(SelectedActor)) return false;

	UInventoryComponent* Inventory = SelectedActor->FindComponentByClass<UInventoryComponent>();
	if (!Inventory) return false;

	auto& State = GetCurrentState();
	if (!State.PendingItemSpawns.IsValidIndex(LootIndex)) return false;

	UItemDefinition* Definition = State.PendingItemSpawns[LootIndex];
	if (!Definition) return false;

	const bool bAdded = Inventory->AddItem(Definition);
	if (!bAdded) return false;

	State.PendingItemSpawns.RemoveAt(LootIndex);

	OnRoomLootChanged.Broadcast();
	return true;
}

bool ADungeonManager::TryDropSelectedItemAt(int32 SlotIndex)
{
	if (bInCombat)
	{
		return false;
	}

	if (!IsValid(SelectedActor)) return false;

	UInventoryComponent* Inventory = SelectedActor->FindComponentByClass<UInventoryComponent>();
	if (!Inventory) return false;

	auto& State = GetCurrentState();
	if (State.PendingItemSpawns.Num() >= RoomLootCapacity) return false;

	if (!Inventory->Items.IsValidIndex(SlotIndex)) return false;

	UItemInstance* Instance = Inventory->Items[SlotIndex];
	if (!Instance || !Instance->Definition) return false;

	UItemDefinition* Definition = Instance->Definition;

	Inventory->DropItemAt(SlotIndex);

	State.PendingItemSpawns.Add(Definition);

	OnRoomLootChanged.Broadcast();
	return true;
}

void ADungeonManager::ShowTutorialStep(ETutorialStep Step)
{
	if (!bTutorialMode) return;

	if (!TutorialWidget && TutorialWidgetClass)
	{
		TutorialWidget = CreateWidget<UTutorialWidget>(
			GetWorld()->GetFirstPlayerController(), TutorialWidgetClass);

		if (TutorialWidget)
		{
			TutorialWidget->AddToViewport(15);
		}
	}

	if (TutorialWidget)
	{
		Cast<UTutorialWidget>(TutorialWidget)->ShowStep(Step);
	}
}

void ADungeonManager::CloseCurrentTutorial()
{
	if (TutorialWidget)
	{
		Cast<UTutorialWidget>(TutorialWidget)->CloseTutorial();
	}
}

TArray<FMinimapRoom> ADungeonManager::GetMinimapRooms() const
{
	TArray<FMinimapRoom> Result;

	if (!Floor) return Result;

	for (int32 X = 0; X < UDungeonFloor::GridSize; ++X)
	{
		for (int32 Y = 0; Y < UDungeonFloor::GridSize; ++Y)
		{
			const FRoomCell& Cell = Floor->Cells[X][Y];
			const FRoomRuntimeState& State = Floor->States[X][Y];

			if (Cell.RoomType == ERoomType::Empty)
			{
				continue;
			}

			FMinimapRoom Room;

			Room.X = X;
			Room.Y = Y;

			Room.bVisited = State.bVisited;
			Room.bCurrent = (Floor->Cursor == FIntPoint(X,Y));
			Room.RoomType = Cell.RoomType;

			Result.Add(Room);
		}
	}

	return Result;
}

void ADungeonManager::ForceShowTutorialStep(ETutorialStep Step)
{
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, [this, Step]()
	{
		ShowTutorialStep(Step);
	}, 0.1f, false);
}
