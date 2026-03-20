// Fill out your copyright notice in the Description page of Project Settings.


#include "HealthBarWidget.h"


float UHealthBarWidget::GetHpPercent() const
{
	return UnitComp ? UnitComp->GetHpPercent() : 0.0f;
}
