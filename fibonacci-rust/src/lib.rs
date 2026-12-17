//! # fibonacci-rust
//!
//! Native Rust implementation of the Fibonacci caching-strategy comparator,
//! mirroring the C++20 stack (`fibonacci-cpp/`): four algorithms behind a
//! common contract, a hand-rolled hash-map cache, an orchestration service
//! with per-measurement cold caches, and a streaming CLI report.
//!
//! The crate has exactly one dependency (`num-bigint`); the cache is written
//! by hand because the point of the exercise is the accounting itself.

#![deny(warnings)]

pub mod algorithm;
pub mod algorithms;
pub mod cache;
pub mod cli;
pub mod constants;
pub mod error;
pub mod models;
pub mod report;
pub mod service;
