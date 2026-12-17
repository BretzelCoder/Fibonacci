// Command-line comparison of the Fibonacci algorithms.
//
// Usage:
//     fibonacci_cli          prompts for n (default 30)
//     fibonacci_cli <n>      non-interactive

#include <exception>
#include <iostream>
#include <optional>
#include <string_view>

#include "fibonacci/cli.hpp"
#include "fibonacci/fibonacci_service.hpp"

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Usage: fibonacci_cli [n]\n";
        return 1;
    }

    try {
        auto service = fibonacci::FibonacciService::with_default_algorithms();

        std::optional<std::string_view> n_argument;
        if (argc == 2) {
            n_argument = argv[1];
        }
        return fibonacci::cli::run(std::cin, std::cout, std::cerr, n_argument, service);
    } catch (const std::exception& error) {
        std::cerr << "Unexpected error: " << error.what() << '\n';
        return 2;
    }
}
