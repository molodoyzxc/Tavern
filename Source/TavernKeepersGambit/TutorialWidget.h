#pragma once

#include "CoreMinimal.h"
#include "DungeonManager.h"
#include "Blueprint/UserWidget.h"
#include "TutorialWidget.generated.h"

UCLASS()
class UTutorialWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ShowStep(ETutorialStep Step);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void CloseTutorial();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget), BlueprintReadOnly, Category = "Tutorial")
	class UTextBlock* DescriptionText;

	UPROPERTY(meta = (BindWidget), BlueprintReadOnly, Category = "Tutorial")
	class UButton* BtnClose;

private:
	UFUNCTION()
	void OnCloseClicked();

	void UpdateContent(ETutorialStep Step);
	ETutorialStep CurrentTutorialStep = ETutorialStep::None;
};
