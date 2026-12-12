#pragma once
#include <utility>
#include <vector>

template <typename T>
class Journal {
 private:
  std::vector<T> items_;

 public:
  void Add(const T& item) { items_.push_back(item); }
  void Add(T&& item) { items_.push_back(std::move(item)); }

  bool empty() const { return items_.empty(); }
  size_t size() const { return items_.size(); }
  decltype(auto) back() const { return items_.back(); }

  auto begin() const { return items_.cbegin(); }
  auto end() const { return items_.cend(); }

  auto TryGet(size_t index) const {
    if (index >= size()) {
      return end();
    }
    return begin() + index;
  }

  size_t PageCount(size_t entries_per_page) const {
    if (empty() || entries_per_page == 0) {
      return 0;
    }
    return (size() - 1) / entries_per_page + 1;
  }
};
