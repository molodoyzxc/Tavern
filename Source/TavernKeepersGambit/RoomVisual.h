#pragma once

#include "DungeonTypes.h"
#include "CoreMinimal.h"
#include "RoomVisual.generated.h"

class UChildActorComponent;

UCLASS()
class ARoomVisual : public AActor
{
	GENERATED_BODY()
public:
	ARoomVisual();

	UFUNCTION(BlueprintCallable)
	void BuildRoom(const FRoomCell& Cell, int32 DecorVariantIndex);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decor")
	TArray<TSubclassOf<AActor>> DecorVariants;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Decor")
	UChildActorComponent* DecorChild = nullptr;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDoorClicked, EDungeonDirection, Direction);
	UPROPERTY(BlueprintAssignable)
	FDoorClicked OnDoorClicked;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns")
	USceneComponent* PlayerSpawn;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Enemy")
	USceneComponent* EnemySpawn1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Enemy")
	USceneComponent* EnemySpawn2;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Enemy")
	USceneComponent* EnemySpawn3;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Enemy")
	USceneComponent* EnemySpawn4;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Enemy")
	USceneComponent* EnemySpawn5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Group")
	USceneComponent* GroupSpawn1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Group")
	USceneComponent* GroupSpawn2;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Group")
	USceneComponent* GroupSpawn3;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Group")
	USceneComponent* GroupSpawn4;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Group")
	USceneComponent* GroupSpawn5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawns|Boss")
	USceneComponent* BossSpawn;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Items")
	USceneComponent* ItemSpawn1;
	
	UFUNCTION(BlueprintCallable, Category="Spawns")
	void GetEnemySpawnPoints(TArray<USceneComponent*>& Out) const;

	UFUNCTION(BlueprintCallable, Category="Group")
	void GetGroupSpawnPoints(TArray<USceneComponent*>& Out) const;

	UFUNCTION(BlueprintCallable, Category="Items")
	void GetItemSpawnPoints(TArray<USceneComponent*>& Out) const;

	UFUNCTION(BlueprintCallable, Category="Boss")
	void GetBossSpawnPoint(TArray<USceneComponent*>& Out) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Treasure")
	TSubclassOf<AActor> TreasureChestClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Treasure")
	USceneComponent* TreasureChestAnchor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Treasure")
	UChildActorComponent* TreasureChestChild = nullptr;

	UFUNCTION(BlueprintCallable, Category="Treasure")
	void SetTreasureVisual(bool bIsTreasureRoom);
	
protected:
	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* FloorMesh;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* WallUp;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* WallDown;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* WallLeft;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* WallRight;
	
	UFUNCTION()
	void HandleDoorOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	void SetWall(UStaticMeshComponent* Wall, bool bOpen, EDungeonDirection Dir);

	UPROPERTY(VisibleAnywhere)
	class UBoxComponent* DoorBoxUp;
	
	UPROPERTY(VisibleAnywhere)
	UBoxComponent* DoorBoxDown;
	
	UPROPERTY(VisibleAnywhere)
	UBoxComponent* DoorBoxLeft;
	
	UPROPERTY(VisibleAnywhere)
	UBoxComponent* DoorBoxRight;

	void ApplyDecorVariant(int32 VariantIndex);
};
