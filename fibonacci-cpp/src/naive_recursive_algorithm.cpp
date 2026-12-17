#include "fibonacci/naive_recursive_algorithm.hpp"

#include <cstdint>

#include "fibonacci/constants.hpp"

namespace fibonacci {

namespace {

// F(kMaxNNaive) = 9,227,465, so the whole recursion fits in 64 bits (it holds up to F(93)).
// Native integers keep the comparison honest: this is the cost of the recursion itself, not
// of big-number arithmetic. The other algorithms use BigInt because they must reach n = 5000.
static_assert(kMaxNNaive <= 93, "naive recursion computes in uint64_t, which overflows after F(93)");

std::uint64_t fib(int n) {
    return n <= 1 ? static_cast<std::uint64_t>(n) : fib(n - 1) + fib(n - 2);
}

}  // namespace

std::string_view NaiveRecursiveAlgorithm::name() const noexcept { return "recursive"; }
std::string_view NaiveRecursiveAlgorithm::label() const noexcept { return "Naive Recursive"; }
std::string_view NaiveRecursiveAlgorithm::time_complexity() const noexcept { return "O(2^n)"; }
std::string_view NaiveRecursiveAlgorithm::space_complexity() const noexcept { return "O(n)"; }
int NaiveRecursiveAlgorithm::max_n() const noexcept { return kMaxNNaive; }
bool NaiveRecursiveAlgorithm::requires_explicit_inclusion() const noexcept { return true; }

BigInt NaiveRecursiveAlgorithm::do_compute(int n) {
    return BigInt{fib(n)};
}

}  // namespace fibonacci
