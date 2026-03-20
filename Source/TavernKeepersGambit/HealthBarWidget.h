// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CombatUnitComponent.h"
#include "Blueprint/UserWidget.h"
#include "HealthBarWidget.generated.h"

UCLASS()
class TAVERNKEEPERSGAMBIT_API UHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Health")
	void SetUnitComponent(UCombatUnitComponent* InComp)
	{
		UnitComp = InComp;
	}

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHpPercent() const;

protected:
	UPROPERTY(BlueprintReadOnly, Category="Health")
	TObjectPtr<UCombatUnitComponent> UnitComp = nullptr;
};
