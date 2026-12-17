#include "fibonacci/report.hpp"

#include <algorithm>
#include <cstddef>
#include <format>
#include <ostream>
#include <string>
#include <vector>

namespace fibonacci {

namespace {

// Inserts a comma between groups of three digits: "19294" -> "19,294".
std::string group_thousands(std::string digits) {
    for (std::ptrdiff_t pos = static_cast<std::ptrdiff_t>(digits.size()) - 3; pos > 0; pos -= 3) {
        digits.insert(static_cast<std::size_t>(pos), ",");
    }
    return digits;
}

void print_comparison(std::ostream& out, const AlgorithmResult& compared,
                      const AlgorithmResult& reference, std::size_t tag_width) {
    if (reference.time_seconds <= 0.0 || compared.time_seconds <= 0.0) {
        return;
    }
    const std::string tag = compared.label + " vs " + reference.label;
    const double percent = compared.time_seconds / reference.time_seconds * 100.0;
    out << std::format("{:<{}} : {:.6f}% of the time ({})\n", tag, tag_width, percent,
                       format_ratio(reference.time_seconds, compared.time_seconds));
}

}  // namespace

std::string format_ratio(double time_ref, double time_cmp) {
    const double ratio = time_ref / time_cmp;
    if (ratio >= 1.0) {
        return std::format("~{}x faster", group_thousands(std::format("{:.0f}", ratio)));
    }
    return std::format("~{}x slower", group_thousands(std::format("{:.0f}", 1.0 / ratio)));
}

void print_report(std::ostream& out, std::ostream& err, const ComputeResponse& response) {
    out << std::format("\n# Evaluation for n = {}\n", response.n);

    std::vector<const AlgorithmResult*> executed;
    for (const AlgorithmResult& entry : response.results) {
        out << std::format("\n--- {} ---\n", entry.label);
        if (entry.skipped) {
            out << std::format("Warning: skipped ({})\n", entry.skip_reason);
            continue;
        }
        executed.push_back(&entry);

        out << "Result : " << entry.result->str() << '\n';
        out << std::format("Time   : {:.9f} seconds\n", entry.time_seconds);
        if (entry.cache_stats) {
            out << std::format("Cache  : Hits={}, Misses={}\n", entry.cache_stats->hits,
                               entry.cache_stats->misses);
        }
    }

    out << "\n--- Integrity Check ---\n";
    if (response.all_match) {
        out << std::format("OK  All {} implementations return the same result.\n", executed.size());
    } else {
        err << "ERROR  Inconsistency detected between results!\n";
    }

    // Every later algorithm is compared with every earlier one: with the four standard
    // algorithms that is the six lines of the Python CLI.
    out << "\n--- Performance Comparison ---\n";
    std::size_t tag_width = 0;
    for (std::size_t later = 1; later < executed.size(); ++later) {
        for (std::size_t earlier = 0; earlier < later; ++earlier) {
            tag_width = std::max(
                tag_width, executed[later]->label.size() + 4 + executed[earlier]->label.size());
        }
    }
    for (std::size_t earlier = 0; earlier < executed.size(); ++earlier) {
        for (std::size_t later = earlier + 1; later < executed.size(); ++later) {
            print_comparison(out, *executed[later], *executed[earlier], tag_width);
        }
    }

    out << "\n--- Summary ---\n";
    out << std::format("Fastest for n={}: {} ({:.9f} s)\n", response.n, response.best_label,
                       response.best_time_seconds);
}

}  // namespace fibonacci
