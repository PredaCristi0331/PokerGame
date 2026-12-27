#pragma once

#include "IBotStrategy.h"

class MediumStrategy : public IBotStrategy
{
public:
	std::pair<PlayerAction, int> decideAction(
		const BotDecisionContext& context
	) const override;
};