//! The interactive / argument-driven entry point, in `std` only.

use std::io::{BufRead, Write};

use crate::constants::{DEFAULT_N, MAX_N};
use crate::report::print_report;
use crate::service::FibonacciService;

/// Parse a signed integer the way the C++ stack does: trimmed input, one
/// leading sign, digits only. Overflow clamps to the `i64` bounds instead of
/// failing, so `n=99999999999999` reports the "exceeds MAX_N" error rather
/// than a parse error.
pub fn parse_integer(text: &str) -> Option<i64> {
    let text = text.trim();
    match text.parse::<i128>() {
        Ok(value) => Some(value.clamp(i64::MIN as i128, i64::MAX as i128) as i64),
        Err(error) => match error.kind() {
            std::num::IntErrorKind::PosOverflow => Some(i64::MAX),
            std::num::IntErrorKind::NegOverflow => Some(i64::MIN),
            _ => None,
        },
    }
}

/// Run one CLI session. `n_argument` is the first command-line argument, if
/// any; without it the user is prompted on `in` (empty answer: default 30).
/// Returns the process exit code.
pub fn run(
    input: &mut dyn BufRead,
    out: &mut impl Write,
    err: &mut impl Write,
    n_argument: Option<&str>,
    service: &mut FibonacciService,
) -> i32 {
    let mut line = String::new();
    match n_argument {
        Some(argument) => line.push_str(argument),
        None => {
            let _ = write!(out, "Enter n (default: {}): ", DEFAULT_N);
            let _ = out.flush();
            if input.read_line(&mut line).is_err() {
                line.clear();
            }
        }
    }

    let mut n = DEFAULT_N;
    if !line.trim().is_empty() {
        match parse_integer(&line) {
            Some(parsed) => n = parsed,
            None => {
                let _ = writeln!(err, "Error: please enter a valid integer.");
                return 1;
            }
        }
    }

    if n < 0 {
        let _ = writeln!(err, "Error: n must be >= 0.");
        return 1;
    }
    if n > MAX_N as i64 {
        let _ = writeln!(
            err,
            "Error: n={} exceeds MAX_N={}. Please choose a smaller value.",
            n, MAX_N
        );
        return 1;
    }

    match service.compute_all(n as i32, /*include_naive=*/ true) {
        Ok(response) => {
            print_report(out, err, &response);
            0
        }
        Err(error) => {
            let _ = writeln!(err, "Error: {}", error);
            1
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::algorithms::IterativeAlgorithm;

    fn fast_service() -> FibonacciService {
        // No naive recursion: keeps every test at interactive speed.
        FibonacciService::new(
            vec![Box::new(IterativeAlgorithm)],
            Box::new(crate::service::RealClock),
        )
    }

    fn run_cli(input: &str, n_argument: Option<&str>) -> (String, String, i32) {
        let mut service = fast_service();
        let mut reader = input.as_bytes();
        let mut out = Vec::new();
        let mut err = Vec::new();
        let code = run(&mut reader, &mut out, &mut err, n_argument, &mut service);
        (
            String::from_utf8(out).unwrap(),
            String::from_utf8(err).unwrap(),
            code,
        )
    }

    #[test]
    fn parse_integer_accepts_signed_and_padded_input() {
        assert_eq!(parse_integer("30"), Some(30));
        assert_eq!(parse_integer("  7 "), Some(7));
        assert_eq!(parse_integer("+5"), Some(5));
        assert_eq!(parse_integer("-3"), Some(-3));
        assert_eq!(parse_integer("0"), Some(0));
    }

    #[test]
    fn parse_integer_rejects_non_integers_and_double_signs() {
        assert_eq!(parse_integer(""), None);
        assert_eq!(parse_integer("   "), None);
        assert_eq!(parse_integer("abc"), None);
        assert_eq!(parse_integer("--5"), None);
        assert_eq!(parse_integer("+-5"), None);
        assert_eq!(parse_integer("3.5"), None);
        assert_eq!(parse_integer("5x"), None);
    }

    #[test]
    fn parse_integer_clamps_overflow_instead_of_failing() {
        assert_eq!(parse_integer("99999999999999999999999"), Some(i64::MAX));
        assert_eq!(parse_integer("-99999999999999999999999"), Some(i64::MIN));
    }

    #[test]
    fn no_argument_prompts_and_defaults_to_30() {
        let (out, err, code) = run_cli("\n", None);
        assert!(out.starts_with("Enter n (default: 30): "));
        assert!(out.contains("# Evaluation for n = 30\n"));
        assert!(err.is_empty());
        assert_eq!(code, 0);
    }

    #[test]
    fn non_interactive_run_uses_the_argument_without_prompting() {
        let (out, err, code) = run_cli("", Some("12"));
        assert!(!out.contains("Enter n"));
        assert!(out.contains("# Evaluation for n = 12\n"));
        assert!(err.is_empty());
        assert_eq!(code, 0);
    }

    #[test]
    fn invalid_input_is_rejected() {
        let (_, err, code) = run_cli("", Some("abc"));
        assert_eq!(err, "Error: please enter a valid integer.\n");
        assert_eq!(code, 1);
        let (_, err, code) = run_cli("not a number\n", None);
        assert_eq!(err, "Error: please enter a valid integer.\n");
        assert_eq!(code, 1);
    }

    #[test]
    fn negative_n_is_rejected() {
        let (_, err, code) = run_cli("", Some("-1"));
        assert_eq!(err, "Error: n must be >= 0.\n");
        assert_eq!(code, 1);
    }

    #[test]
    fn n_above_max_is_rejected() {
        let (_, err, code) = run_cli("", Some("5001"));
        assert_eq!(
            err,
            "Error: n=5001 exceeds MAX_N=5000. Please choose a smaller value.\n"
        );
        assert_eq!(code, 1);
    }

    #[test]
    fn huge_overflowing_n_reports_the_bound_not_the_parse_failure() {
        let (_, err, code) = run_cli("", Some("99999999999999999999999"));
        assert!(err.contains("exceeds MAX_N=5000"));
        assert_eq!(code, 1);
    }

    #[test]
    fn a_real_run_prints_the_full_report() {
        let (out, err, code) = run_cli("", Some("100"));
        assert!(out.contains("--- Iterative ---\n"));
        assert!(out.contains("Result : 354224848179261915075\n"));
        assert!(out.contains("--- Integrity Check ---\n"));
        assert!(out.contains("OK  All 1 implementations return the same result.\n"));
        assert!(out.contains("--- Summary ---\n"));
        assert!(out.contains("Fastest for n=100: Iterative ("));
        assert!(err.is_empty());
        assert_eq!(code, 0);
    }

    #[test]
    fn real_clock_service_is_usable_from_the_cli() {
        let mut service = FibonacciService::with_default_algorithms();
        let mut reader = "10\n".as_bytes();
        let mut out = Vec::new();
        let mut err = Vec::new();
        let code = run(&mut reader, &mut out, &mut err, None, &mut service);
        assert_eq!(code, 0);
    }
}
