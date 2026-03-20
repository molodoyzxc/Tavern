#pragma once

#include "TavernGameInstance.generated.h"

UCLASS()
class TAVERNKEEPERSGAMBIT_API UGI_TavernGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	bool bTutorialMode = true;
};