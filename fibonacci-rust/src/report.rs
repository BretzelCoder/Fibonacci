//! Report rendering, streaming to writable sinks so it is testable without
//! spawning a process.

use crate::models::{AlgorithmResult, ComputeResponse};

/// Long results are shown as leading + trailing digits with the digit count,
/// like the Java view: 20 digits at each end beyond 40 displayed digits.
const MAX_DISPLAYED_DIGITS: usize = 40;
const EDGE_DIGITS: usize = 20;

/// Formats one result value, abbreviating it when it is too long to be
/// useful in a terminal ("38789…2863125 (1045 digits)").
pub fn format_result(result: &num_bigint::BigUint) -> String {
    let digits = result.to_string();
    if digits.len() <= MAX_DISPLAYED_DIGITS {
        return digits;
    }
    format!(
        "{}…{} ({} digits)",
        &digits[..EDGE_DIGITS],
        &digits[digits.len() - EDGE_DIGITS..],
        digits.len()
    )
}

/// Inserts a comma between groups of three digits: "19294" -> "19,294".
pub fn group_thousands(digits: &str) -> String {
    let bytes = digits.as_bytes();
    let mut grouped = String::with_capacity(digits.len() + digits.len() / 3);
    for (index, byte) in bytes.iter().enumerate() {
        if index > 0 && (bytes.len() - index) % 3 == 0 {
            grouped.push(',');
        }
        grouped.push(*byte as char);
    }
    grouped
}

/// "~12x faster" / "~5x slower", with thousands separators.
pub fn format_ratio(time_ref: f64, time_cmp: f64) -> String {
    let ratio = time_ref / time_cmp;
    if ratio >= 1.0 {
        format!("~{}x faster", group_thousands(&format!("{:.0}", ratio)))
    } else {
        format!(
            "~{}x slower",
            group_thousands(&format!("{:.0}", 1.0 / ratio))
        )
    }
}

fn print_comparison(
    out: &mut impl std::io::Write,
    compared: &AlgorithmResult,
    reference: &AlgorithmResult,
    tag_width: usize,
) {
    if reference.time_seconds <= 0.0 || compared.time_seconds <= 0.0 {
        return;
    }
    let tag = format!("{} vs {}", compared.label, reference.label);
    let percent = compared.time_seconds / reference.time_seconds * 100.0;
    let _ = writeln!(
        out,
        "{:<width$} : {:.6}% of the time ({})",
        tag,
        percent,
        format_ratio(reference.time_seconds, compared.time_seconds),
        width = tag_width
    );
}

/// Renders the full comparison report: one block per algorithm, integrity
/// check, pairwise performance comparison and summary.
pub fn print_report(
    out: &mut impl std::io::Write,
    err: &mut impl std::io::Write,
    response: &ComputeResponse,
) {
    let _ = writeln!(out, "\n# Evaluation for n = {}", response.n);

    let mut executed: Vec<&AlgorithmResult> = Vec::new();
    for entry in &response.results {
        let _ = writeln!(out, "\n--- {} ---", entry.label);
        if entry.skipped {
            let reason = entry.skip_reason.as_deref().unwrap_or("");
            let _ = writeln!(out, "Warning: skipped ({})", reason);
            continue;
        }
        executed.push(entry);

        let result = entry
            .result
            .as_ref()
            .map(format_result)
            .unwrap_or_default();
        let _ = writeln!(out, "Result : {}", result);
        let _ = writeln!(out, "Time   : {:.9} seconds", entry.time_seconds);
        if let Some(stats) = entry.cache_stats {
            let _ = writeln!(out, "Cache  : Hits={}, Misses={}", stats.hits, stats.misses);
        }
    }

    let _ = write!(out, "\n--- Integrity Check ---\n");
    if response.all_match {
        let _ = writeln!(
            out,
            "OK  All {} implementations return the same result.",
            executed.len()
        );
    } else {
        let _ = writeln!(err, "ERROR  Inconsistency detected between results!");
    }

    // Every later algorithm is compared with every earlier one: with the four
    // standard algorithms that is the six lines of the Python CLI.
    let _ = write!(out, "\n--- Performance Comparison ---\n");
    let mut tag_width = 0;
    for later in 1..executed.len() {
        for earlier in 0..later {
            tag_width = tag_width.max(
                executed[later].label.len() + 4 + executed[earlier].label.len(),
            );
        }
    }
    for earlier in 0..executed.len() {
        for later in earlier + 1..executed.len() {
            print_comparison(out, executed[later], executed[earlier], tag_width);
        }
    }

    let _ = write!(out, "\n--- Summary ---\n");
    let _ = writeln!(
        out,
        "Fastest for n={}: {} ({:.9} s)",
        response.n, response.best_label, response.best_time_seconds
    );
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::algorithms::{IterativeAlgorithm, NaiveRecursiveAlgorithm};
    use num_bigint::BigUint;

    fn sample_response(all_match: bool) -> ComputeResponse {
        let naive = NaiveRecursiveAlgorithm;
        let iterative = IterativeAlgorithm;
        let mut first = AlgorithmResult::describe(&naive, 30);
        first.result = Some(BigUint::from(832040u64));
        first.time_seconds = 0.1;
        let mut second = AlgorithmResult::describe(&iterative, 30);
        second.result = Some(BigUint::from(832040u64));
        second.time_seconds = 0.05;
        let skipped = AlgorithmResult::skipped(&naive, 50, "Excluded by user.");
        let mut response = ComputeResponse::new(30);
        response.results = vec![first, second, skipped];
        response.all_match = all_match;
        response.best_label = "Iterative".to_owned();
        response.best_time_seconds = 0.05;
        response
    }

    #[test]
    fn group_thousands_separates_every_three_digits() {
        assert_eq!(group_thousands("8"), "8");
        assert_eq!(group_thousands("815"), "815");
        assert_eq!(group_thousands("19294"), "19,294");
        assert_eq!(group_thousands("1234567"), "1,234,567");
    }

    #[test]
    fn format_ratio_rounds_and_grouping() {
        assert_eq!(format_ratio(0.1, 0.05), "~2x faster");
        assert_eq!(format_ratio(0.05, 0.1), "~2x slower");
        assert_eq!(format_ratio(8154.0, 1.0), "~8,154x faster");
    }

    #[test]
    fn short_results_are_printed_in_full() {
        assert_eq!(format_result(&BigUint::from(832040u64)), "832040");
    }

    #[test]
    fn long_results_are_abbreviated_with_their_digit_count() {
        let digits: String = "1234567890".repeat(6); // 60 digits
        let value: BigUint = digits.parse().unwrap();
        let formatted = format_result(&value);
        assert_eq!(&formatted[..20], "12345678901234567890");
        assert!(formatted.contains('…'));
        assert!(formatted.ends_with("(60 digits)"));
    }

    #[test]
    fn report_lists_results_times_and_cache_statistics() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(true));
        let text = String::from_utf8(out).unwrap();
        assert!(text.contains("\n# Evaluation for n = 30\n"));
        assert!(text.contains("\n--- Naive Recursive ---\n"));
        assert!(text.contains("Result : 832040\n"));
        assert!(text.contains("Time   : 0.100000000 seconds\n"));
        assert!(text.contains("Time   : 0.050000000 seconds\n"));
        assert!(err.is_empty());
    }

    #[test]
    fn skipped_entries_show_their_reason() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(true));
        let text = String::from_utf8(out).unwrap();
        assert!(text.contains("Warning: skipped (Excluded by user.)\n"));
    }

    #[test]
    fn integrity_check_is_printed_when_everything_matches() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(true));
        let text = String::from_utf8(out).unwrap();
        assert!(text.contains("OK  All 2 implementations return the same result.\n"));
        assert!(err.is_empty());
    }

    #[test]
    fn inconsistency_goes_to_the_error_stream() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(false));
        assert!(!out.is_empty());
        assert_eq!(
            String::from_utf8(err).unwrap(),
            "ERROR  Inconsistency detected between results!\n"
        );
    }

    #[test]
    fn pairwise_comparisons_are_aligned_and_ordered() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(true));
        let text = String::from_utf8(out).unwrap();
        // Width = "Iterative".len() + 4 + "Naive Recursive".len() = 9 + 4 + 15 = 28.
        let expected = "Iterative vs Naive Recursive : 50.000000% of the time (~2x faster)\n";
        assert!(text.contains(expected), "missing line: {}", expected);
        assert!(text.contains("\n--- Performance Comparison ---\n"));
    }

    #[test]
    fn summary_names_the_fastest_algorithm() {
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &sample_response(true));
        let text = String::from_utf8(out).unwrap();
        assert!(text.contains("Fastest for n=30: Iterative (0.050000000 s)\n"));
    }

    #[test]
    fn zero_times_skip_the_pair() {
        let mut response = sample_response(true);
        response.results[0].time_seconds = 0.0;
        let mut out = Vec::new();
        let mut err = Vec::new();
        print_report(&mut out, &mut err, &response);
        let text = String::from_utf8(out).unwrap();
        assert!(!text.contains("% of the time"));
    }
}
