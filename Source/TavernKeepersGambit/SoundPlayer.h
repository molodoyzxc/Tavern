#pragma once

#include "CoreMinimal.h"
#include "SoundPlayer.generated.h"

UCLASS()
class TAVERNKEEPERSGAMBIT_API USoundPlayer : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Audio", meta=(WorldContext="WorldContextobject"))
	static void Play2D(const UObject* WorldContextObject, USoundBase* Sound, float Volume = 1.0f, float Pitch = 1.0f);
};
