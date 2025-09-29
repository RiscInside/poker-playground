#include <filesystem>
#include <iostream>
#include <poker/Range.hpp>
#include <poker/RangeLoader.hpp>

int main() {
  const std::filesystem::path source = __FILE__;
  const std::filesystem::path test_dir = source.parent_path();
  const std::filesystem::path poker_dir = test_dir.parent_path();
  const std::filesystem::path range_path = poker_dir / "config" / "rangeOp.txt";

  poker::Range opRange = poker::loadRangeFromPioTxt(range_path.string());
  std::cout << opRange;
  return 0;
}
