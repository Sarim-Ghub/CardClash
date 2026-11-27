// SampleMatch.cpp

#include "SampleMatch.h"

bool SampleMatch::addSamplePlayers(GameEngine& engine)
{
    return engine.addPlayer(1, "Ali").ok
        && engine.addPlayer(2, "Sara").ok
        && engine.addPlayer(3, "Hamza").ok
        && engine.addPlayer(4, "Zoya").ok;
}

CardColor SampleMatch::favouriteColor(const SinglyLinkedList& hand)
{
    const CardColor colors[4] = {CardColor::Red, CardColor::Blue,
                                 CardColor::Green, CardColor::Yellow};
    CardColor best = CardColor::Red;
    int bestCount = -1;
    for (CardColor color : colors) {
        int count = static_cast<int>(hand.searchByColor(color).size());
        if (count > bestCount) {
            best = color;
            bestCount = count;
        }
    }
    return best;
}

ActionResult SampleMatch::playOneTurn(GameEngine& engine)
{
    int playerId = engine.currentPlayerId();
    const SinglyLinkedList* hand = engine.handOf(playerId);
    if (hand == nullptr) {
        return ActionResult::fail("No current player.");
    }

    std::vector<int> playable = engine.playableCardIds(playerId);
    if (!playable.empty()) {
        if (hand->count() == 2) {
            engine.callClash(playerId);           // remember to say CLASH
        }
        int cardId = playable.front();
        CardColor color = CardColor::Wild;
        const Card* card = hand->searchById(cardId);
        if (card != nullptr && card->isWild()) {
            color = favouriteColor(*hand);
        }
        return engine.playCard(playerId, cardId, color);
    }
    if (engine.canPass(playerId)) {
        return engine.passTurn(playerId);
    }
    return engine.drawCard(playerId);
}

int SampleMatch::playToEnd(GameEngine& engine, int maxActions)
{
    int actions = 0;
    while (engine.phase() == GamePhase::Playing && actions < maxActions) {
        playOneTurn(engine);
        actions++;
    }
    return actions;
}
