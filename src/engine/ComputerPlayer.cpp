// ComputerPlayer.cpp

#include "ComputerPlayer.h"

CardColor ComputerPlayer::favouriteColor(const SinglyLinkedList& hand)
{
    const CardColor colors[4] = {CardColor::Red, CardColor::Blue, CardColor::Green, CardColor::Yellow};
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

namespace {

// The player who will move after 'playerId' (walks the circular list in the
// current direction, skipping disconnected players). Read-only.
const PlayerNode* nextPlayerAfter(const GameEngine& engine, int playerId)
{
    const CircularLinkedList& list = engine.players();
    const PlayerNode* node = list.searchPlayer(playerId);
    if (node == nullptr) {
        return nullptr;
    }
    // Collect the circle once so we can also step "backwards".
    std::vector<const PlayerNode*> order;
    const PlayerNode* walk = list.head();
    for (int i = 0; i < list.size(); i++, walk = walk->next) {
        order.push_back(walk);
    }
    int index = 0;
    for (int i = 0; i < static_cast<int>(order.size()); i++) {
        if (order[i] == node) {
            index = i;
        }
    }
    int n = static_cast<int>(order.size());
    int step = engine.isClockwise() ? 1 : -1;
    for (int k = 1; k < n; k++) {
        const PlayerNode* candidate = order[((index + step * k) % n + n) % n];
        if (candidate->player.status == PlayerStatus::Active) {
            return candidate;
        }
    }
    return nullptr;
}

// Fewest cards among the active players other than 'a' and 'b'.
int fewestCardsExcept(const GameEngine& engine, int a, int b)
{
    int fewest = 1000;
    const PlayerNode* walk = engine.players().head();
    for (int i = 0; i < engine.players().size(); i++, walk = walk->next) {
        if (walk->player.id != a && walk->player.id != b && walk->player.status == PlayerStatus::Active) {
            fewest = std::min(fewest, walk->hand->count());
        }
    }
    return fewest;
}

bool isAction(const Card& card)
{
    return card.type == CardType::Skip || card.type == CardType::Reverse || card.type == CardType::DrawTwo;
}

}

int ComputerPlayer::chooseCard(const GameEngine& engine, int playerId, BotLevel level, CardColor& color)
{
    const SinglyLinkedList* hand = engine.handOf(playerId);
    std::vector<int> playable = engine.playableCardIds(playerId);
    if (hand == nullptr || playable.empty()) {
        return -1;
    }
    color = favouriteColor(*hand);

    if (level == BotLevel::Easy) {
        return playable.front();                // first valid card from the head
    }

    // ---- Normal: give every playable card a score, play the best ----
    const PlayerNode* next = nextPlayerAfter(engine, playerId);
    int nextCards = next ? next->hand->count() : 99;
    // "Dangerous" = close to winning, or clearly the leader (fewer cards than everybody else).
    bool nextIsDangerous = next != nullptr
        && (nextCards <= 2 || nextCards < fewestCardsExcept(engine, playerId, next->player.id));
    int myCards = hand->count();

    int bestId = -1;
    int bestScore = -1000000;
    for (int id : playable) {
        const Card* card = hand->searchById(id);
        if (card == nullptr) {
            continue;
        }
        int score = card->points();                       // dump expensive cards first
        if (card->isWild()) {
            score -= 200;                                 // keep wilds for later...
            if (card->type == CardType::WildDrawFour && nextIsDangerous) {
                score += 260;                             // ...unless the next player is close to winning
            }
            if (myCards <= 2) {
                score += 150;                             // or we are about to win
            }
        } else {
            if (card->color == engine.activeColor()) {
                score += 40;                              // keep the current colour
            }
            if (isAction(*card)) {
                score += nextIsDangerous ? 120 : -15;     // hit the leader, otherwise save it
            }
            // Changing colour is better if we hold many cards of the new colour.
            score += 5 * static_cast<int>(hand->searchByColor(card->color).size());
        }
        if (score > bestScore) {
            bestScore = score;
            bestId = id;
        }
    }
    return bestId;
}

ActionResult ComputerPlayer::playTurn(GameEngine& engine, BotLevel level, int turnNumber)
{
    int playerId = engine.currentPlayerId();
    const SinglyLinkedList* hand = engine.handOf(playerId);
    if (hand == nullptr) {
        return ActionResult::fail("No current player.");
    }
    CardColor color = CardColor::Wild;
    int cardId = chooseCard(engine, playerId, level, color);
    if (cardId != -1) {
        // Easy forgets to call CLASH every third time; Normal never forgets.
        bool remembers = level == BotLevel::Normal || turnNumber % 3 != 0;
        if (hand->count() == 2 && remembers) {
            engine.callClash(playerId);
        }
        const Card* card = hand->searchById(cardId);
        return engine.playCard(playerId, cardId, (card && card->isWild()) ? color : CardColor::Wild);
    }
    if (engine.canPass(playerId)) {
        return engine.passTurn(playerId);
    }
    return engine.drawCard(playerId);
}
