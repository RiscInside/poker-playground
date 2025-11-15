#pragma once

#include <cstdint>
#include <functional>
#include <iostream>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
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

inline std::string_view to_string(Suit s) {
  switch (s) {
  case Suit::Diamonds:
    return "d";
  case Suit::Clubs:
    return "c";
  case Suit::Hearts:
    return "h";
  case Suit::Spades:
    return "s";
  }
  return "Unknown"; // fallback (should never happen)
}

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

inline std::string_view to_string(Rank r) {
  switch (r) {
  case Rank::Two:
    return "2";
  case Rank::Three:
    return "3";
  case Rank::Four:
    return "4";
  case Rank::Five:
    return "5";
  case Rank::Six:
    return "6";
  case Rank::Seven:
    return "7";
  case Rank::Eight:
    return "8";
  case Rank::Nine:
    return "9";
  case Rank::Ten:
    return "T";
  case Rank::Jack:
    return "J";
  case Rank::Queen:
    return "Q";
  case Rank::King:
    return "K";
  case Rank::Ace:
    return "A";
  }
  return "Unknown"; // fallback (should never happen)
}

struct Card {
  Card(Rank rank, Suit suit)
      : raw((static_cast<uint8_t>(suit) << 4) | static_cast<uint8_t>(rank)) {}
  Card(uint8_t raw) : raw(raw) {}
  Card() : raw(0) {}

  friend std::ostream &operator<<(std::ostream &out, const Card &card) {
    out << to_string(card.rank()) << to_string(card.suit());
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

struct Combo {
  Combo(Card c1, Card c2) {
    if (c1 > c2) {
      first = c1;
      second = c2;
    } else {
      first = c2;
      second = c1;
    }
  }

  Combo() {}

  Card first;
  Card second;

  constexpr bool operator==(const Combo &other) const noexcept {
    return first == other.first && second == other.second;
  }

  friend std::ostream &operator<<(std::ostream &out, const Combo &hand) {
    out << hand.first << " " << hand.second;
    return out;
  }
};

struct CardSet {
  constexpr CardSet() = default;
  constexpr CardSet(uint64_t raw) : raw(raw) {}

  void insertCard(Card card) { raw |= (1ull << card.raw); }
  void removeCard(Card card) { raw &= ~(1ull << card.raw); }
  void removeSet(const CardSet &other) { raw &= ~other.raw; }
  void removeHand(const Combo &hand) {
    removeCard(hand.first);
    removeCard(hand.second);
  }

  std::optional<Card> getFirstCard() const {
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
  static constexpr CardSet FULL() { return CardSet(0x1fff1fff1fff1fffULL); };
};
} // namespace poker

namespace std {
template <> struct hash<poker::Card> {
  std::size_t operator()(const poker::Card &card) const noexcept {
    return std::hash<uint8_t>{}(card.raw);
  }
};

template <> struct hash<poker::Combo> {
  std::size_t operator()(const poker::Combo &h) const noexcept {
    std::size_t h1 = std::hash<decltype(h.first)>{}(h.first);
    std::size_t h2 = std::hash<decltype(h.second)>{}(h.second);
    // Combine hashes
    std::size_t seed = h1;
    seed ^= h2 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    return seed;
  }
};
} // namespace std
