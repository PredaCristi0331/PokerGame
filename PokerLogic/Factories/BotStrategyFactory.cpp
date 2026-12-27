#include "BotStrategyFactory.h"

#include "../Strategies/EasyStrategy.h"
#include "../Strategies/MediumStrategy.h"
#include "../Strategies/HardStrategy.h"

std::unique_ptr<IBotStrategy> BotStrategyFactory::createStrategy(
	BotDifficulty difficulty
)
{
	switch (difficulty)
	{
	case BotDifficulty::Easy:
		return std::make_unique<EasyStrategy>();

	case BotDifficulty::Medium:
		return std::make_unique<MediumStrategy>();

	case BotDifficulty::Hard:
		return std::make_unique<HardStrategy>();
	}

	return std::make_unique<EasyStrategy>();
}