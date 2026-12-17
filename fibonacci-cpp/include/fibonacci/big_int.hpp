#pragma once

#include <boost/multiprecision/cpp_int.hpp>

namespace fibonacci {

/// Arbitrary-precision integer. F(5000) has 1045 digits; uint64 overflows after F(93).
using BigInt = boost::multiprecision::cpp_int;

}  // namespace fibonacci
