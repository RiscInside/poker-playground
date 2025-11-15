#include <extern/SKPokerEval-develop/src/SevenEval.h>
#include <iostream>

int main() {
  unsigned int rank = SevenEval::GetRank(0, 4, 8, 12, 16, 20, 24);
  std::cout << rank;
  return 0;
}
