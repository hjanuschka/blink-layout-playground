// blinkie/cache.h - layout result cache. M12.
//
// The cache keys on (LayoutObject*, ConstraintSpace). Two layouts of the
// same node with the same constraint space return the same LayoutResult.
// Invalidation walks up: SetNeedsLayout(box) invalidates that entry and
// every ancestor entry up to the root.

#pragma once

#include <blinkie/constraint_space.h>
#include <blinkie/layout_result.h>
#include <blinkie/node.h>

#include <cstddef>
#include <unordered_map>
#include <utility>

namespace blinkie {

class LayoutCache {
 public:
  std::shared_ptr<const PhysicalFragment> Get(const LayoutObject* o,
                                              const ConstraintSpace& cs) {
    Key k{o, cs};
    auto it = map_.find(k);
    if (it == map_.end()) { ++misses_; return nullptr; }
    ++hits_;
    return it->second;
  }
  void Put(const LayoutObject* o, const ConstraintSpace& cs,
           std::shared_ptr<const PhysicalFragment> f) {
    map_[Key{o, cs}] = std::move(f);
  }
  // Invalidate all entries for o (any constraint space).
  void Invalidate(const LayoutObject* o) {
    for (auto it = map_.begin(); it != map_.end();) {
      if (it->first.first == o) it = map_.erase(it);
      else ++it;
    }
  }
  void Clear() { map_.clear(); hits_ = 0; misses_ = 0; }

  size_t hits() const { return hits_; }
  size_t misses() const { return misses_; }
  size_t size() const { return map_.size(); }

 private:
  using Key = std::pair<const LayoutObject*, ConstraintSpace>;
  struct KeyHash {
    size_t operator()(const Key& k) const noexcept {
      size_t h1 = std::hash<const void*>{}(k.first);
      size_t h2 = ConstraintSpaceHash{}(k.second);
      return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
  };
  std::unordered_map<Key, std::shared_ptr<const PhysicalFragment>, KeyHash> map_;
  size_t hits_ = 0;
  size_t misses_ = 0;
};

}  // namespace blinkie
