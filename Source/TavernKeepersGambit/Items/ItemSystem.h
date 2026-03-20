#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ItemSystem.generated.h"

class UCombatUnitComponent;
class ACombatManager;

UENUM(BlueprintType)
enum class EItemType : uint8
{
	Passive,
	Active,
};

USTRUCT(BlueprintType)
struct FItemMods
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddPhysicalDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddMagicDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddPureDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddArmor = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddMagicResist = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float AddEvasion = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddStrength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddAgility = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AddIntelligence = 0;
};

UCLASS(BlueprintType)
class UItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemType Type = EItemType::Passive;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bUnique = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FItemMods Mods;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 CooldownRooms = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<class UItemLogic> LogicClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMesh> PickupMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
	FVector PickupScale = FVector(1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI")
	TObjectPtr<UTexture2D> Icon = nullptr;
};

USTRUCT(BlueprintType)
struct FItemEffectContext
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<ACombatManager> Combat = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> OwnerUnit = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> TargetUnit = nullptr;
};

UCLASS(Blueprintable, Abstract, EditInlineNew, DefaultToInstanced)
class UItemLogic : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent)
	void OnPickup(const FItemEffectContext& Ctx);

	virtual void OnPickup_Implementation(const FItemEffectContext&)
	{
	}

	UFUNCTION(BlueprintNativeEvent)
	void OnDrop(const FItemEffectContext& Ctx);

	virtual void OnDrop_Implementation(const FItemEffectContext&)
	{
	}

	UFUNCTION(BlueprintNativeEvent)
	void OnBeforeAttack(FItemEffectContext& Ctx);

	virtual void OnBeforeAttack_Implementation(FItemEffectContext&)
	{
	}

	UFUNCTION(BlueprintNativeEvent)
	void OnHit(FItemEffectContext& Ctx);

	virtual void OnHit_Implementation(FItemEffectContext&)
	{
	}

	UFUNCTION(BlueprintNativeEvent)
	void OnActivate(FItemEffectContext& Ctx);

	virtual void OnActivate_Implementation(FItemEffectContext&)
	{
	}
};

UCLASS(BlueprintType)
class UItemInstance : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UItemDefinition> Definition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced)
	TObjectPtr<UItemLogic> Logic;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 RemainingCooldown = 0;

	void Init(UItemDefinition* InDefinition)
	{
		Definition = InDefinition;
		if (Definition && Definition->LogicClass)
			Logic = NewObject<UItemLogic>(this, Definition->LogicClass);
		RemainingCooldown = 0;
	}


	bool IsActive() const
	{
		return Definition && Definition->Type == EItemType::Active;
	}

	bool CanActivate() const
	{
		return IsActive() && RemainingCooldown <= 0;
	}

	void StartCooldown()
	{
		if (IsActive()) RemainingCooldown = Definition->CooldownRooms;
	}

	void ReduceCooldownOneRoom()
	{
		if (RemainingCooldown > 0) --RemainingCooldown;
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup=(Inventory), meta=(BlueprintSpawnableComponent))
class UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static const int32 MaxSlots = 5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<UItemInstance>> Items;
	UPROPERTY(BlueprintAssignable)
	FOnInventoryChanged OnChanged;

	UCombatUnitComponent* GetUnit() const;

	bool HasItemId(FName Id) const
	{
		for (const UItemInstance* Item : Items)
			if (Item && Item->Definition && Item->Definition->ItemId == Id) return true;
		return false;
	}

	UFUNCTION(BlueprintCallable)
	bool AddItem(UItemDefinition* Definition)
	{
		if (!Definition) return false;
		if (Items.Num() >= MaxSlots) return false;
		if (Definition->bUnique && HasItemId(Definition->ItemId)) return false;

		UItemInstance* Inst = NewObject<UItemInstance>(this);
		Inst->Init(Definition);
		Items.Add(Inst);

		UE_LOG(LogTemp, Log, TEXT("[INVENTORY] Added item '%s' %d/%d items"), *Inst->Definition->DisplayName.ToString(),
		       Items.Num(), MaxSlots);

		ApplyAllMods();
		CallPickup(Inst);
		OnChanged.Broadcast();
		return true;
	}

	UFUNCTION(BlueprintCallable)
	void DropItemAt(int32 Index)
	{
		if (!Items.IsValidIndex(Index)) return;
		UItemInstance* Inst = Items[Index];
		CallDrop(Inst);
		Items.RemoveAt(Index);
		ApplyAllMods();
		OnChanged.Broadcast();
	}

	UFUNCTION(BlueprintCallable)
	bool ActivateItemAt(int32 Index, const FItemEffectContext& BaseCtx)
	{
		if (!Items.IsValidIndex(Index)) return false;
		UItemInstance* Inst = Items[Index];
		if (!Inst || !Inst->CanActivate()) return false;

		FItemEffectContext Ctx = BaseCtx;
		if (Inst->Logic) Inst->Logic->OnActivate(Ctx);
		Inst->StartCooldown();
		OnChanged.Broadcast();
		return true;
	}

	UFUNCTION(BlueprintCallable)
	void ReduceCooldownsAfterClearedRoom()
	{
		for (UItemInstance* Inst : Items)
			if (Inst && Inst->IsActive()) Inst->ReduceCooldownOneRoom();
		OnChanged.Broadcast();
	}

	UFUNCTION(BlueprintPure, Category="Inevntory|UI")
	int32 GetMaxSlots() const
	{
		return MaxSlots;
	}

	UFUNCTION(BlueprintPure, Category="Inevntory|UI")
	UItemInstance* GetItemAt(int32 Index) const
	{
		return Items.IsValidIndex(Index) ? Items[Index] : nullptr;
	}

	UFUNCTION(BlueprintPure, Category="Inevntory|UI")
	FText GetItemNameAt(int32 Index) const
	{
		const UItemInstance* Instance = GetItemAt(Index);
		if (!Instance || !Instance->Definition)
		{
			return FText::FromString(TEXT("Empty"));
		}
		return Instance->Definition->DisplayName;
	}

	UFUNCTION(BlueprintPure, Category="Inevntory|UI")
	bool HasItemAt(int32 Index) const
	{
		return GetItemAt(Index) != nullptr;
	}

private:
	void ApplyAllMods();

	void CallPickup(UItemInstance* Inst)
	{
		if (!Inst || !Inst->Logic) return;
		FItemEffectContext Ctx;
		Ctx.OwnerUnit = GetOwner();
		Inst->Logic->OnPickup(Ctx);
	}

	void CallDrop(UItemInstance* Inst)
	{
		if (!Inst || !Inst->Logic) return;
		FItemEffectContext Ctx;
		Ctx.OwnerUnit = GetOwner();
		Inst->Logic->OnDrop(Ctx);
	}
};

UCLASS()
class AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup()
	{
		PrimaryActorTick.bCanEverTick = false;
		RootComponent = CreateDefaultSubobject<USceneComponent>("Root");
		Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UItemDefinition> Def;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	void SetDefinition(UItemDefinition* InDef)
	{
		Def = InDef;
		if (Def && Def->PickupMesh)
		{
			Mesh->SetStaticMesh(Def->PickupMesh);
			SetActorScale3D(Def->PickupScale);
			SetActorRotation(FRotator(0.0f, 90.0f, 0.0f));
		}
	}

	UFUNCTION(BlueprintCallable)
	void PickupBy(AActor* Picker)
	{
		UE_LOG(LogTemp, Warning,
		       TEXT("[PickupBy] Called. Picker=%s, Def=%s"),
		       Picker ? *Picker->GetName() : TEXT("null"),
		       Def ? *Def->ItemId.ToString() : TEXT("null"));

		if (!Picker || !Def)
		{
			UE_LOG(LogTemp, Warning, TEXT("[PickupBy] No picker or no Def"));
			return;
		}

		if (UInventoryComponent* Inv = Picker->FindComponentByClass<UInventoryComponent>())
		{
			const bool bAdded = Inv->AddItem(Def);
			UE_LOG(LogTemp, Warning, TEXT("[PickupBy] AddItem result = %s"), bAdded ? TEXT("true") : TEXT("false"));

			if (bAdded)
			{
				UE_LOG(LogTemp, Warning, TEXT("[PickupBy] Destroying pickup"));
				Destroy();
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[PickupBy] No InventoryComponent on Picker"));
		}
	}
};
