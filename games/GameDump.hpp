#pragma once

#include <optional>
#include <ostream>
#include <utility>
#include <variant>

#include <games/ExtensiveGame.hpp>
#include <games/PerInfoSetActionTable.hpp>

namespace games {

/// @brief A single class containing reference to a game and pointers to all
/// side tables to display all of them together
class GameDump {
public:
  GameDump(const ExtensiveGame &game) : _game(game) {}

  /// @brief Attach a table to the game dump display
  /// @param table Table to display. Data from the table will be shown for each
  /// action at each info set
  /// @return *this (for chaining)
  GameDump &withInfoSetActionTable(const PerInfoSetActionTable<double> &table) {
    _doubleInfoSetTables.push_back(&table);
    return *this;
  }

  /// @brief Attach a table to the game dump display
  /// @param table Table to display. Data from the table will be shown for each
  /// action at each info set
  /// @return *this (for chaining)
  GameDump &withInfoSetActionTable(const PerInfoSetActionTable<float> &table) {
    _floatInfoSetTables.push_back(&table);
    return *this;
  }

private:
  struct ViaPlayerAction {
    InformationSetId parentInfoSet;
    size_t parentActionIndex;
  };

  struct ViaChance {
    Probability probability;
  };

  /// @brief Link explaining how this game state is reached from the parent.
  /// Used to display parent-related information (e.g. chance probability) when
  /// visiting the node
  using ParentRef = std::variant<std::monostate, ViaPlayerAction, ViaChance>;

  friend std::ostream &operator<<(std::ostream &out, const GameDump &dump);

  /// @brief Print information from tables about action at a given information
  /// set (e.g. regrets, rewards, strategy sum, etc)
  /// @param out Output stream
  /// @param infoSetId Information set ID
  /// @param actionIdx Action index
  void dumpPlayerActionMetadata(std::ostream &out, InformationSetId infoSetId,
                                size_t actionIdx) const;

  /// @brief Display information about parent-child game tree connection when
  /// visiting the node
  /// @param out Output stream
  /// @param ref Reference to the parent
  void dumpParentRef(std::ostream &out, const ParentRef &ref) const;

  void printNode(std::ostream &out, NodeId id, int depth,
                 ParentRef parentRef = {}) const;

  const ExtensiveGame &_game;
  std::vector<const PerInfoSetActionTable<double> *> _doubleInfoSetTables;
  std::vector<const PerInfoSetActionTable<float> *> _floatInfoSetTables;
};

} // namespace games
