#pragma once

#include <array>
#include <vector>

#include "../Enums/GameStage.h"
#include "../Models/Card.h"

/**
 * @brief Datele transmise strategiei pentru alegerea unei acțiuni de bot.
 *
 * Contextul conține informații despre cărți, etapa, pot și costul acțiunii.
 * Este furnizat strategiei la fiecare decizie.
 */
struct BotDecisionContext
{
    std::array<Card, 2> privateCards; ///< Cărțile private ale botului.
    std::vector<Card> communityCards; ///< Cărțile comune deja distribuite.
    GameStage stage;                  ///< Etapa curentă a mâinii.
    int callAmount;                   ///< Suma necesară pentru a egala pariul.
    int minimumRaiseAmount;            ///< Raise-ul minim permis.
    int playerChips;                   ///< Fisele botului.
    int potSize;                       ///< Valoarea curentă a potului.
    int playersInHand;                 ///< Jucători care nu au foldat.
    int playersWhoCanAct;              ///< Jucători care mai pot acționa.
    int playerIndex;                   ///< Indexul botului.
    int dealerIndex;                   ///< Indexul dealerului.
};

/**
 * @brief Contractul unei strategii de decizie pentru bot.
 *
 * Implementările aleg o acțiune pe baza contextului primit. Alegerea
 * strategiei concrete este responsabilitatea fabricii de strategii.
 */
class IBotStrategy
{
public:
    virtual ~IBotStrategy() = default;

    /**
     * @brief Alege acțiunea și suma asociată pentru bot.
     * @param context Starea relevantă a jocului.
     * @return Perechea formată din acțiune și sumă.
     */
    virtual std::pair<PlayerAction, int> decideAction(
        const BotDecisionContext& context
    ) const = 0;
};