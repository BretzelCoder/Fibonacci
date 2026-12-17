#include "fibonacci/algorithm.hpp"

#include <stdexcept>
#include <string>

namespace fibonacci {

BigInt Algorithm::compute(int n) {
    if (n < 0) {
        throw std::out_of_range("n must be >= 0, was " + std::to_string(n));
    }
    if (n > max_n()) {
        throw std::out_of_range("n must be <= " + std::to_string(max_n()) + " for " +
                                std::string{label()} + ", was " + std::to_string(n));
    }
    return do_compute(n);
}

}  // namespace fibonacci
