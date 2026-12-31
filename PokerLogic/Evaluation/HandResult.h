#pragma once

#include <vector>

#include "../Enums/CardRank.h"
#include "HandRank.h"
/**
 * @brief Clasificarea și departajarea unei mâini evaluate.
 */
struct HandResult
{
	HandRank rank; ///< Categoria mâinii.
	std::vector<CardRank> tieBreakers;///< Rangurile folosite la departajare.
};