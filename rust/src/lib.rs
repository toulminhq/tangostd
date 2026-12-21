//! TANGDOWN 표준 함수 패키지(Go `github.com/tangine/tangstd/go`의 Rust 포트).
//! 모듈마다 TANGDOWN가 부르는 rule·do 함수와 그 등록표 `FUNCS`가 있다.

#![allow(clippy::type_complexity)]

mod internal;

pub mod approve;
pub mod auth;
pub mod authz;
pub mod cache;
pub mod client;
pub mod config;
pub mod crypto;
pub mod errors;
pub mod expression;
pub mod feature;
pub mod file;
pub mod google;
pub mod image;
pub mod mail;
pub mod mfa;
pub mod moderate;
pub mod pagination;
pub mod policy;
pub mod price;
pub mod queue;
pub mod redact;
pub mod response;
pub mod session;
pub mod state;
pub mod storage;
pub mod text;
