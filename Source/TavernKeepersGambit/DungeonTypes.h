#pragma once

#include "CoreMinimal.h"
#include "../Items/ItemSystem.h"
#include "DungeonTypes.generated.h"

UENUM(BlueprintType)
enum class EDungeonDirection : uint8
{
	Up UMETA(DisplayName = "Up"),
	Down UMETA(DisplayName = "Down"),
	Left UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right")
};

UENUM(BlueprintType)
enum class ERoomType : uint8
{
	Empty UMETA(DisplayName = "Empty"),
	Start UMETA(DisplayName = "Start"),
	Normal UMETA(DisplayName = "Normal"),
	Enemy UMETA(DisplayName = "Enemy"),
	Item UMETA(DisplayName = "Item"),
	Boss UMETA(DisplayName = "Boss"),
};

USTRUCT(BlueprintType)
struct FRoomDoors
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUp = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bDown = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLeft = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRight = false;

	bool Has(EDungeonDirection Direction) const
	{
		switch (Direction)
		{
			case EDungeonDirection::Up: return bUp;
			case EDungeonDirection::Down: return bDown;
			case EDungeonDirection::Left: return bLeft;
			case EDungeonDirection::Right: return bRight;
		}
		return false;
	}

	void Set(EDungeonDirection Direction, bool bOpen)
	{
		switch (Direction)
		{
			case EDungeonDirection::Up: bUp = bOpen; break;
			case EDungeonDirection::Down: bDown = bOpen; break;
			case EDungeonDirection::Left: bLeft = bOpen; break;
			case EDungeonDirection::Right: bRight = bOpen; break;
		}
	}
};

USTRUCT(BlueprintType)
struct FRoomCell
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERoomType RoomType = ERoomType::Empty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRoomDoors Doors;
};

USTRUCT(BlueprintType)
struct FRoomRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bVisited = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCleared = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<AActor>> PendingEnemySpawns;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UItemDefinition>> PendingItemSpawns;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DecorVariantIndex = -1;
};

USTRUCT(BlueprintType)
struct FMinimapRoom
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 X = -1;

	UPROPERTY(BlueprintReadOnly)
	int32 Y = -1;

	UPROPERTY(BlueprintReadOnly)
	bool bVisited = false;

	UPROPERTY(BlueprintReadOnly)
	bool bCurrent = false;

	UPROPERTY(BlueprintReadOnly)
	ERoomType RoomType = ERoomType::Empty;
};
