#pragma once

#include <cstdint>
#include <functional>
#include <iostream>
#include <optional>
#include <ostream>
#include <vector>

namespace poker {

enum class Suit : uint8_t {
  Diamonds = 0,
  Clubs = 1,
  Hearts = 2,
  Spades = 3,
  FirstSeen = 0,
  SecondSeen = 1,
  ThirdSeen = 2,
  FourthSeen = 3,
};

enum class Rank : uint8_t {
  Two = 0,
  Three = 1,
  Four = 2,
  Five = 3,
  Six = 4,
  Seven = 5,
  Eight = 6,
  Nine = 7,
  Ten = 8,
  Jack = 9,
  Queen = 10,
  King = 11,
  Ace = 12
};

struct Card {
  Card(Rank rank, Suit suit)
      : raw((static_cast<uint8_t>(suit) << 4) | static_cast<uint8_t>(rank)) {}
  Card(uint8_t raw) : raw(raw) {}

  Card() {}

  friend std::ostream &operator<<(std::ostream &out, const Card &card) {
    out << static_cast<int>(card.rank()) << " "
        << static_cast<int>(card.suit());
    return out;
  }

  Rank rank() const { return static_cast<Rank>(raw & 0x0F); }
  Suit suit() const { return static_cast<Suit>((raw >> 4) & 0x0F); }

  void setRank(Rank rank) {
    raw = (raw & 0xF0) | (static_cast<uint8_t>(rank) & 0x0F);
  }

  void setSuit(Suit suit) {
    raw = (raw & 0x0F) | ((static_cast<uint8_t>(suit) & 0x0F) << 4);
  }
  auto operator<=>(const Card &other) const = default;

  uint8_t raw;
};

struct CardSet {
  constexpr CardSet() = default;
  constexpr CardSet(uint64_t raw) : raw(raw) {}

  void insertCard(Card card) { raw |= (1ull << card.raw); }
  void removeCard(Card card) { raw &= ~(1ull << card.raw); }

  std::optional<Card> getFirstFard() const {
    if (raw == 0)
      return std::nullopt;
    return Card(std::countr_zero(raw));
  }

  size_t size() const { return std::popcount(raw); }

  std::vector<Card> toVector() const {
    std::vector<Card> cards;
    cards.reserve(size());
    uint64_t temp = raw;
    while (temp) {
      int idx = std::countr_zero(temp);
      cards.emplace_back(static_cast<uint8_t>(idx));
      temp &= ~(1ull << idx);
    }
    return cards;
  }

  uint64_t raw{0};
  static CardSet FULL() { return CardSet(0x1fff1fff1fff1fffULL); };
};
} // namespace poker

namespace std {
template <> struct hash<poker::Card> {
  std::size_t operator()(const poker::Card &card) const noexcept {
    return std::hash<uint8_t>{}(card.raw);
  }
};
} // namespace std