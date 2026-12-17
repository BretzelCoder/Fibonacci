//! Binary entry point: everything lives in the library so tests cover the
//! real code paths.

#![deny(warnings)]

use std::io::{self, BufRead, Write};

use fibonacci_rust::{cli, service::FibonacciService};

fn main() {
    let n_argument = std::env::args().nth(1);
    let mut service = FibonacciService::with_default_algorithms();
    let stdin = io::stdin();
    let stdout = io::stdout();
    let stderr = io::stderr();
    let code = cli::run(
        &mut stdin.lock() as &mut dyn BufRead,
        &mut stdout.lock(),
        &mut stderr.lock(),
        n_argument.as_deref(),
        &mut service,
    );
    let _ = stdout.lock().flush();
    std::process::exit(code);
}
