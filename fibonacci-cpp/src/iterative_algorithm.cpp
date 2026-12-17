#include "fibonacci/iterative_algorithm.hpp"

#include <utility>

#include "fibonacci/constants.hpp"

namespace fibonacci {

std::string_view IterativeAlgorithm::name() const noexcept { return "iterative"; }
std::string_view IterativeAlgorithm::label() const noexcept { return "Iterative"; }
std::string_view IterativeAlgorithm::time_complexity() const noexcept { return "O(n)"; }
std::string_view IterativeAlgorithm::space_complexity() const noexcept { return "O(1)"; }
int IterativeAlgorithm::max_n() const noexcept { return kMaxN; }

BigInt IterativeAlgorithm::do_compute(int n) {
    BigInt a{0};
    BigInt b{1};
    for (int i = 0; i < n; ++i) {
        a += b;       // a = F(i) + F(i+1) = F(i+2)
        swap(a, b);   // (a, b) = (F(i+1), F(i+2))
    }
    return a;
}

}  // namespace fibonacci
