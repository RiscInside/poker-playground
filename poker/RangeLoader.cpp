#include <poker/RangeLoader.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <poker/Card.hpp>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace poker {

// Helper: convert rank char ('A','K','Q'...) to integer 0�12
int rankFromChar(char r) {
  static const std::string ranks = "23456789TJQKA";
  auto pos = ranks.find(std::toupper(r));
  if (pos == std::string::npos)
    throw std::runtime_error("Invalid rank: " + std::string(1, r));
  return static_cast<int>(pos);
}

// You�ll need a function that expands a shorthand like "AKs" into
// all the actual two-card Combos for your Card/Combo encoding.
std::vector<Combo> expandHandDescriptor(const std::string &desc) {
  std::vector<Combo> combos;

  // Parse ranks
  if (desc.size() < 2)
    throw std::runtime_error("Invalid hand: " + desc);
  int r1 = rankFromChar(desc[0]);
  int r2 = rankFromChar(desc[1]);

  bool suited = false;
  bool offsuit = false;
  if (desc.size() >= 3) {
    if (desc[2] == 's')
      suited = true;
    else if (desc[2] == 'o')
      offsuit = true;
  }

  // Generate combos (example for 52-card deck, suits 0..3)
  for (int s1 = 0; s1 < 4; ++s1) {
    for (int s2 = 0; s2 < 4; ++s2) {
      if (r1 == r2 && s1 >= s2)
        continue; // avoid duplicates in pairs
      if (suited && s1 != s2)
        continue;
      if (offsuit && s1 == s2)
        continue;

      Card c1(static_cast<Rank>(r1), static_cast<Suit>(s1));
      Card c2(static_cast<Rank>(r2), static_cast<Suit>(s2));
      combos.emplace_back(c1, c2);
    }
  }

  return combos;
}

// Main loader
Range loadRangeFromPioTxt(const std::string &filename) {
  Range range;
  std::ifstream in(filename);
  if (!in)
    throw std::runtime_error("Could not open file: " + filename);

  std::string line;
  while (std::getline(in, line)) {
    if (line.empty())
      continue;

    std::replace(line.begin(), line.end(), ',', ' ');

    std::stringstream ss(line);
    std::string token;
    while (ss >> token) {
      // token format: HAND or HAND:WEIGHT
      std::string handStr = token;
      double weight = 1.0;

      auto pos = token.find(':');
      if (pos != std::string::npos) {
        handStr = token.substr(0, pos);
        weight = std::stod(token.substr(pos + 1));
      }

      auto combos = expandHandDescriptor(handStr);
      for (const Combo &c : combos) {
        range.setHandProbability(c, weight);
      }
    }
  }

  return range;
}
} // namespace poker
