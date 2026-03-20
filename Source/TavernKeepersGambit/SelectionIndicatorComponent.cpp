#include "SelectionIndicatorComponent.h"

#include "DungeonManager.h"
#include "CombatManager.h"

#include "Components/DecalComponent.h"
#include "Kismet/GameplayStatics.h"

USelectionIndicatorComponent::USelectionIndicatorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USelectionIndicatorComponent::BeginPlay()
{
	Super::BeginPlay();

	InspectDecal = CreateDecal(TEXT("InspectDecal"), InspectDecalMaterial, InspectDecalSize);
	AttackerDecal = CreateDecal(TEXT("AttackerDecal"), AttackerDecalMaterial, AttackerDecalSize);
	TargetDecal = CreateDecal(TEXT("TargetDecal"), TargetDecalMaterial, TargetDecalSize);

	if (ADungeonManager* DM = FindDungeonManager())
	{
		DM->OnSelectedChanged.AddDynamic(this, &USelectionIndicatorComponent::HandleSelectedChanged);
		HandleSelectedChanged(DM->GetSelectedActor());
		
		if (ACombatManager* CM = DM->GetCombatManager())
		{
			CM->OnAttackerChanged.AddDynamic(this, &USelectionIndicatorComponent::HandleAttackerChanged);
			CM->OnTargetChanged.AddDynamic(this, &USelectionIndicatorComponent::HandleTargetChanged);
			CM->OnSelectionsCleared.AddDynamic(this, &USelectionIndicatorComponent::HandleSelectionsCleared);

			HandleSelectionsCleared();
		}
		else
		{
			DM->OnCombatManagerReady.AddDynamic(this, &USelectionIndicatorComponent::HandleCombatManagerReady);
		}
	}
}

void USelectionIndicatorComponent::HandleCombatManagerReady(ACombatManager* CM)
{
	if (!CM) return;

	CM->OnAttackerChanged.AddDynamic(this, &USelectionIndicatorComponent::HandleAttackerChanged);
	CM->OnTargetChanged.AddDynamic(this, &USelectionIndicatorComponent::HandleTargetChanged);
	CM->OnSelectionsCleared.AddDynamic(this, &USelectionIndicatorComponent::HandleSelectionsCleared);

	HandleSelectionsCleared();
}

UDecalComponent* USelectionIndicatorComponent::CreateDecal(const FName Name, UMaterialInterface* Mat, const FVector& Size) const
{
	if (!Mat) return nullptr;

	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent()) return nullptr;

	UDecalComponent* Decal = NewObject<UDecalComponent>(Owner, Name);
	if (!Decal) return nullptr;

	Decal->RegisterComponent();
	Decal->AttachToComponent(Owner->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	Decal->SetRelativeLocation(RelativeLocation);
	Decal->SetRelativeRotation(RelativeRotation);
	Decal->DecalSize = Size;
	Decal->SetDecalMaterial(Mat);
	Decal->SetHiddenInGame(true);

	return Decal;
}

void USelectionIndicatorComponent::HandleSelectedChanged(AActor* Selected)
{
	if (!InspectDecal) return;

	const bool bIsInspectSelected = (Selected == GetOwner());
	InspectDecal->SetHiddenInGame(!(bIsInspectSelected && !bCombatSelectionActive));
}

void USelectionIndicatorComponent::HandleAttackerChanged(AActor* Attacker)
{
	if (AttackerDecal)
	{
		const bool bIsAttacker = (Attacker == GetOwner());
		AttackerDecal->SetHiddenInGame(!bIsAttacker);
	}

	bCombatSelectionActive = (Attacker != nullptr);

	if (InspectDecal && bCombatSelectionActive)
	{
		InspectDecal -> SetHiddenInGame(true);
	}
	else
	{
		if (ADungeonManager* DM = FindDungeonManager())
		{
			HandleSelectedChanged(DM -> GetSelectedActor());
		}
	}
}

void USelectionIndicatorComponent::HandleTargetChanged(AActor* Target)
{
	if (TargetDecal)
	{
		const bool bIsTarget = (Target == GetOwner());
		TargetDecal->SetHiddenInGame(!bIsTarget);
	}

	if (Target != nullptr)
	{
		bCombatSelectionActive = true;
		if (InspectDecal) InspectDecal->SetHiddenInGame(true);
	}
}

void USelectionIndicatorComponent::HandleSelectionsCleared()
{
	if (AttackerDecal) AttackerDecal->SetHiddenInGame(true);
	if (TargetDecal) TargetDecal->SetHiddenInGame(true);

	bCombatSelectionActive = false;

	if (ADungeonManager* DM = FindDungeonManager())
	{
		HandleSelectedChanged(DM -> GetSelectedActor());
	}
	else if (InspectDecal)
	{
		InspectDecal->SetHiddenInGame(true);
	}
}

ADungeonManager* USelectionIndicatorComponent::FindDungeonManager() const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(World, ADungeonManager::StaticClass(), Found);
	return Found.Num() > 0 ? Cast<ADungeonManager>(Found[0]) : nullptr;
}

ACombatManager* USelectionIndicatorComponent::FindCombatManager() const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(World, ACombatManager::StaticClass(), Found);
	return Found.Num() > 0 ? Cast<ACombatManager>(Found[0]) : nullptr;
}
