// Fill out your copyright notice in the Description page of Project Settings.


#include "DungeonGameMode.h"

ADungeonGameMode::ADungeonGameMode()
{
	DefaultPawnClass = nullptr;
	bStartPlayersAsSpectators = true;
}

APawn* ADungeonGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	return nullptr;
}

void ADungeonGameMode::StartPlay()
{
	Super::StartPlay();

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->bAutoManageActiveCameraTarget = false;
	}
}