#pragma once

#include <array>

#include "../Models/Card.h"
#include "HandResult.h"
/**
 * @brief Rezultatul evaluării mâinii unui jucător la showdown.
 */
struct ShowdownPlayerResult
{
	int playerIndex;///< Indexul jucătorului.
	std::array<Card, 2> privateCards;///< Cărțile private ale jucătorului.
	HandResult handResult;///< Mâna evaluată.
};