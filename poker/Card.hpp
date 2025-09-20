#pragma once

#include <cstdint>
#include <optional>
#include <ostream>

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

  friend std::ostream &operator<<(std::ostream &out, const Card &card);

  uint8_t rank() const { return static_cast<Rank>(raw & 0x0F); }
  uint8_t suit() const { return static_cast<Suit>((raw >> 4) & 0x0F); }

  void setRank(Rank rank) { raw = (raw & 0xF0) | ((static_cast<uint8_t>(rank) & 0x0F);
  }
  void setSuit(Suit suit) {
    raw = (raw & 0x0F) | ((static_cast<uint8_t>(suit) & 0x0F) << 4);
  }
  auto operator<=>(const Card &other) = default;

  uint8_t raw;
};

namespace std {
template <> struct hash<poker::Card> {
  std::size_t operator()(const poker::Card &card) const noexcept {
    return std::hash<uint8_t>{}(card.raw);
  }
};
} // namespace std

struct CardSet {
  insertCard(Card card) { raw |= (1ull << card.raw); }
  removeCard(Card card) { raw &= ~(1ull << card.raw); }

  std::optional<Card> getFirstFard() const {
    if (raw == 0)
      return std::nullopt;
    return Card(std::countr_zero(raw));
  }

  constexpr static CardSet FULL = CardSet{0x1fff1fff1fff1fffull};

  uint64_t raw{0};
};

} // namespace poker