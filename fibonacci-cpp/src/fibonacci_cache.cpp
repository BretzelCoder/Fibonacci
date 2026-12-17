#include "fibonacci/fibonacci_cache.hpp"

#include <utility>

namespace fibonacci {

const BigInt* FibonacciCache::find(int n) {
    const auto it = entries_.find(n);
    if (it == entries_.end()) {
        ++misses_;
        return nullptr;
    }
    ++hits_;
    return &it->second;
}

void FibonacciCache::put(int n, BigInt value) {
    entries_.insert_or_assign(n, std::move(value));
}

void FibonacciCache::clear() {
    entries_.clear();
    hits_ = 0;
    misses_ = 0;
}

}  // namespace fibonacci
