#include "ItemSystem.h"

#include "CombatUnitComponent.h"

UCombatUnitComponent* UInventoryComponent::GetUnit() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UCombatUnitComponent>() : nullptr;
}

void UInventoryComponent::ApplyAllMods()
{
	UCombatUnitComponent* Unit = GetUnit();
	if(!Unit) return;

	auto& S = Unit->Stats;
	S.BonusPhysicalDamage=0;
	S.BonusMagicDamage=0;
	S.BonusPureDamage=0;
	S.BonusArmor=0;
	S.BonusMagicResist=0;
	S.BonusEvasionChance=0;
	S.BonusStrength=0;
	S.BonusAgility=0;
	S.BonusIntelligence=0;

	for(const UItemInstance* Inst : Items)
	{
		if(!Inst || !Inst->Definition) continue;
      
		const FItemMods& M = Inst->Definition->Mods;
		S.BonusPhysicalDamage += M.AddPhysicalDamage;
		S.BonusMagicDamage += M.AddMagicDamage;
		S.BonusPureDamage += M.AddPureDamage;
		S.BonusArmor += M.AddArmor;
		S.BonusMagicResist += M.AddMagicResist;
		S.BonusEvasionChance += M.AddEvasion;
		S.BonusStrength += M.AddStrength;
		S.BonusAgility += M.AddAgility;
		S.BonusIntelligence += M.AddIntelligence;
	}
	Unit->RecalcHp();
}