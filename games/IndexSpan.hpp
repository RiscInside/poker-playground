#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace games {

/// @brief Indexed span (similar to a normal pointer + size span, but uses
/// indices as memory locations aren't fixed)
struct IndexSpan {
  size_t startIndex;
  size_t size;

  template <class T> std::span<T> asSpanIn(std::span<T> outer) const {
    return std::span{outer.data() + startIndex, size};
  }

  template <class T> std::span<T> asSpanIn(std::vector<T> &outer) const {
    return std::span{outer.data() + startIndex, size};
  }

  template <class T>
  std::span<const T> asSpanIn(const std::vector<T> &outer) const {
    return std::span{outer.data() + startIndex, size};
  }
};

} // namespace games
