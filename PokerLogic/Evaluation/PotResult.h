#pragma once

#include <vector>
/**
 * @brief Rezultatul unui pot și lista câștigătorilor lui.
 */
struct PotResult
{
	int amount;///< Valoarea potului distribuit.
	std::vector<int> winners;///< Indicii câștigătorilor.
};