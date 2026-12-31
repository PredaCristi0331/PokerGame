#pragma once

#include <vector>

#include "ShowdownPlayerResult.h"
#include "PotResult.h"
/**
 * @brief Rezultatul complet al showdown-ului.
 */
struct ShowdownResult
{
	std::vector<ShowdownPlayerResult> players;///< Mâinile evaluate.
	std::vector<PotResult> pots; ///< Distribuția poturilor.
};