#pragma once

#include "IBotStrategy.h"

class HardStrategy : public IBotStrategy
{
public:
	std::pair<PlayerAction, int> decideAction(
		const BotDecisionContext& context
	) const override;
};