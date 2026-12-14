use super::init::CONFIG;
use super::ownership_mapping::OwnershipMapping;

/// [`init`](super::init)이 저장한 ownership 매핑.
pub fn ownerships() -> Vec<OwnershipMapping> {
    CONFIG.read().unwrap_or_else(|e| e.into_inner()).1.clone()
}
