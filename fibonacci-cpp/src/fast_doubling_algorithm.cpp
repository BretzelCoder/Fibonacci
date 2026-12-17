#include "fibonacci/fast_doubling_algorithm.hpp"

#include <bit>

#include "fibonacci/constants.hpp"

namespace fibonacci {

std::string_view FastDoublingAlgorithm::name() const noexcept { return "fast-doubling"; }
std::string_view FastDoublingAlgorithm::label() const noexcept { return "Fast Doubling"; }
std::string_view FastDoublingAlgorithm::time_complexity() const noexcept { return "O(log n)"; }
std::string_view FastDoublingAlgorithm::space_complexity() const noexcept { return "O(1)"; }
int FastDoublingAlgorithm::max_n() const noexcept { return kMaxN; }

BigInt FastDoublingAlgorithm::do_compute(int n) {
    // Invariant: after processing the top bits of n, (current, next) = (F(k), F(k+1))
    // where k is the number formed by those bits. Each further bit doubles k, and adds one
    // when the bit is set. n == 0 has no bits, so the loop is skipped and F(0) is returned.
    BigInt current{0};
    BigInt next{1};

    const int bits = std::bit_width(static_cast<unsigned>(n));
    for (int bit = bits - 1; bit >= 0; --bit) {
        const BigInt doubled = current * (2 * next - current);       // F(2k)
        const BigInt doubledPlusOne = current * current + next * next;  // F(2k+1)

        if (((n >> bit) & 1) != 0) {
            current = doubledPlusOne;           // F(2k+1)
            next = doubled + doubledPlusOne;    // F(2k+2)
        } else {
            current = doubled;                  // F(2k)
            next = doubledPlusOne;              // F(2k+1)
        }
    }
    return current;
}

}  // namespace fibonacci
