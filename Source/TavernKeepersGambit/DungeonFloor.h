#pragma once

#include "CoreMinimal.h"
#include "DungeonTypes.h"
#include "DungeonFloor.generated.h"

UCLASS()
class UDungeonFloor : public UObject
{
	GENERATED_BODY()

public:
	static constexpr int32 GridSize = 10;

	FRoomCell Cells[GridSize][GridSize];
	FRoomRuntimeState States[GridSize][GridSize];

	FIntPoint Start = FIntPoint(-1, -1);
	FIntPoint Boss = FIntPoint(-1, -1);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FIntPoint Cursor = FIntPoint(-1, -1);

	void GenerateRandom(int32 LevelIndex, FRandomStream& Rng);
	void GenerateTutorial();

	bool IsInside(const FIntPoint& Point) const
	{
		return Point.X>=0 && Point.X<GridSize && Point.Y>=0 && Point.Y<GridSize;	
	};

	bool CanMove(const FIntPoint& From, const FIntPoint& To) const;
	static EDungeonDirection DirectionTo(const FIntPoint& From, const FIntPoint& To);

private:
	TArray<FIntPoint> Visited;

	void ResetGrid();
	void OpenDoorsBetween(const FIntPoint& A, const FIntPoint& B);
	int32 CountVisitedNeighbors(const FIntPoint& P) const;
	void BFSBuild(const FIntPoint& StartP, int32 TargetRooms, FRandomStream& Rng);
	TArray<FIntPoint> GetNeighbors(const FIntPoint& P) const;
	FIntPoint Farthest(const FIntPoint& StartP) const;
	TArray<FIntPoint> DeadEndsExcept(const FIntPoint& Exclude) const;
	void AssignTypesIsaacStyle(const TArray<FIntPoint>& DeadEnds, FRandomStream& Rng);

	static int32 MinRoomsForLevel(int32 LevelIndex)
	{
		static const int32 MinArr[5] = {10,12,13,14,16};
		return MinArr[FMath::Clamp(LevelIndex, 0, 4)];
	}

	static int32 TargetRoomsForLevel(int32 LevelIndex, FRandomStream& Rng)
	{
		const int32 Base = Rng.RandRange(0,1) + 5 + int32(LevelIndex*2.6f) + 3;
		const int32 MinRooms = MinRoomsForLevel(LevelIndex);
		const int32 Target = FMath::Max(Base, MinRooms);
		return FMath::Min(Target, GridSize*GridSize);
	}
};
