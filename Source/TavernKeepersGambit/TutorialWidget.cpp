#include "TutorialWidget.h"
#include "DungeonManager.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void UTutorialWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (BtnClose)
	{
		BtnClose->OnClicked.AddDynamic(this, &UTutorialWidget::OnCloseClicked);
	}
}

void UTutorialWidget::ShowStep(ETutorialStep Step)
{
	if (CurrentTutorialStep == Step) return;

	CurrentTutorialStep = Step;
	UpdateContent(Step);
	SetVisibility(ESlateVisibility::Visible);
}

void UTutorialWidget::CloseTutorial()
{
	SetVisibility(ESlateVisibility::Hidden);
}

void UTutorialWidget::OnCloseClicked()
{
	CloseTutorial();
}

void UTutorialWidget::UpdateContent(ETutorialStep Step)
{
	if (!DescriptionText) return;

	FText Text;

	switch (Step)
	{
	case ETutorialStep::Intro:
		Text = FText::FromString(
			TEXT(
				"Подземелье\n"
				"Основы\n\n"
				"Ты находишься в стартовой комнате\n"
				"Используй стрелки ↑ ↓ ← → для передвижения\n"
				"ЛКМ по юниту - осмотреть его статы\n"
				"Выбранный юнит подсвечивается снизу\n"
				"Справа снизу находится миникарта\n"
				"Зеленый - текущая, желтый - сокровищница, белый - пустая, красный - враги\n\n"
				"Для продолжения идите НАЛЕВО"
				));
		break;

	case ETutorialStep::TreasureRoom:
		Text = FText::FromString(
			TEXT(
				"Сокровищница\n"
				"В таких комнатах спавнятся артефакты и в них находится большой сундук\n\n"
				"Слева сверху находится инвентарь выбранного юнита\n"
				"Слева снизу находятся предметы находящиеся в текущей комнате\n"
				"Для того чтобы взять предмет надо выбрать юнита и нажать на сам предмет\n"
				"Для того чтобы выложить предмет надо выбрать юнита и нажать на предмет в его инвентаре\n\n"
				"Для продолжения подберите предмет и идите в комнату с врагами НАВЕРХ"
				));
		break;

	case ETutorialStep::Combat:
		Text = FText::FromString(
			TEXT(
				"Система боя\n\n"
				"Статы вражеских юнитов можно осматривать так же как и союзных\n"
				"Для выбора союзного юнита который будет атаковать надо нажать ПКМ по нему\n"
				"После этого он будет подсвечиваться зеленым кругом\n"
				"Для выбора вражеского юнита надо так же нажать по нему ПКМ и он будет подсвечиваться красным кругом\n"
				"Для совершения атаки надо нажать ENTER"
				));
		break;

	case ETutorialStep::BossHint:
		Text = FText::FromString(
			TEXT(
				"Босс побежден\n\n"
				"Нажми N чтобы вернуться в таверну"
				));
		break;

	default:
		Text = FText::FromString(TEXT("Шаг туториала не найден"));
		break;
	}

	DescriptionText->SetText(Text);
}
