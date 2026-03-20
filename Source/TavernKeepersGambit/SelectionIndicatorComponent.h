#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SelectionIndicatorComponent.generated.h"

class ADungeonManager;
class ACombatManager;
class UDecalComponent;
class UMaterialInterface;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class USelectionIndicatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USelectionIndicatorComponent();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category="Selection|Inspect")
	TObjectPtr<UMaterialInterface> InspectDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category="Selection|Inspect")
	FVector InspectDecalSize = FVector(64.f, 120.f, 120.f);

	UPROPERTY(EditAnywhere, Category="Selection|Combat")
	TObjectPtr<UMaterialInterface> AttackerDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category="Selection|Combat")
	FVector AttackerDecalSize = FVector(64.f, 120.f, 120.f);

	UPROPERTY(EditAnywhere, Category="Selection|Combat")
	TObjectPtr<UMaterialInterface> TargetDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category="Selection|Combat")
	FVector TargetDecalSize = FVector(64.f, 120.f, 120.f);

	UPROPERTY(EditAnywhere, Category="Selection|Transform")
	FVector RelativeLocation = FVector(0.f, 0.f, -88.f);

	UPROPERTY(EditAnywhere, Category="Selection|Transform")
	FRotator RelativeRotation = FRotator(-90.f, 0.f, 0.f);

private:
	UPROPERTY()
	TObjectPtr<UDecalComponent> InspectDecal = nullptr;
	UPROPERTY()
	TObjectPtr<UDecalComponent> AttackerDecal = nullptr;
	UPROPERTY()
	TObjectPtr<UDecalComponent> TargetDecal = nullptr;

	UFUNCTION()
	void HandleSelectedChanged(AActor* Selected);

	UFUNCTION()
	void HandleAttackerChanged(AActor* Attacker);

	UFUNCTION()
	void HandleTargetChanged(AActor* Target);

	UFUNCTION()
	void HandleSelectionsCleared();

	ADungeonManager* FindDungeonManager() const;
	ACombatManager* FindCombatManager() const;

	UDecalComponent* CreateDecal(const FName Name, UMaterialInterface* Mat, const FVector& Size) const;

	UFUNCTION()
	void HandleCombatManagerReady(ACombatManager* CM);

	bool bCombatSelectionActive = false;
};
