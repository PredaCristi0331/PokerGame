#include "PokerUI.h"
#include "MainMenuWidget.h"
#include "PokerTableWidget.h"

#include "../PokerLogic/API/Interfaces/IGame.h"
#include "../PokerLogic/Enums/BotDifficulty.h"

#include <utility>

namespace
{
	BotDifficulty toBotDifficulty(int difficulty)
	{
		switch (difficulty)
		{
		case 1:
			return BotDifficulty::Medium;
		case 2:
			return BotDifficulty::Hard;
		case 0:
		default:
			return BotDifficulty::Easy;
		}
	}
}

PokerUI::PokerUI(QWidget* parent)
	: QMainWindow(parent)
{
	ui.setupUi(this);

	resize(1100, 680);

	showMainMenu();
}

PokerUI::~PokerUI()
{
}

void PokerUI::showMainMenu()
{
	auto* menu = new MainMenuWidget(this);

	setCentralWidget(menu);

	connect(menu, &MainMenuWidget::startGameRequested,
		this,
		[this](const QString& name, int avatar, int difficulty)
		{
			const BotDifficulty botDifficulty = toBotDifficulty(difficulty);

			auto game = IGame::createGame(
				name.toStdString(),
				botDifficulty
			);

			auto* table = new PokerTableWidget(
				std::move(game),
				avatar,
				botDifficulty,
				this
			);

			setCentralWidget(table);

			connect(table, &PokerTableWidget::homeRequested,
				this, &PokerUI::showMainMenu);
		});
}