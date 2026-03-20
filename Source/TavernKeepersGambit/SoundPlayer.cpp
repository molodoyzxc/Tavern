#include "SoundPlayer.h"

#include "Kismet/GameplayStatics.h"

void USoundPlayer::Play2D(const UObject* WorldContextObject, USoundBase* Sound, float Volume, float Pitch)
{
	if (!WorldContextObject || !Sound) return;

	UGameplayStatics::PlaySound2D(WorldContextObject, Sound, Volume, Pitch);
}
