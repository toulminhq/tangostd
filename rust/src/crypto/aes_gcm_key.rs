use std::error::Error;

use aes_gcm::aead::Aead;
use aes_gcm::aes::Aes192;
use aes_gcm::{Aes128Gcm, Aes256Gcm, AesGcm, KeyInit};

/// GCM 넌스 길이(Go `gcm.NonceSize()`).
pub(super) const NONCE_SIZE: usize = 12;

/// hex 키로 만든 AES-GCM(Go `aes.NewCipher` + `cipher.NewGCM`). Go처럼 16·24·32바이트 키(AES-128,
/// -192, -256)를 받는다. `encrypt`와 `decrypt`가 같이 쓰는 비공개 도우미다(Go에는 따로 없다).
pub(super) enum Gcm {
    A128(Box<Aes128Gcm>),
    A192(Box<AesGcm<Aes192, aes_gcm::aead::consts::U12>>),
    A256(Box<Aes256Gcm>),
}

impl Gcm {
    /// hex 문자열 `key`를 풀어 AES-GCM을 만든다. hex 오류나 AES 키 길이가 아니면
    /// (`crypto/aes: invalid key size N`) 오류다.
    pub(super) fn from_hex(key: &str) -> Result<Gcm, Box<dyn Error>> {
        let kb = hex::decode(key).map_err(|e| format!("encoding/hex: {e}"))?;
        let bad = || format!("crypto/aes: invalid key size {}", kb.len());
        Ok(match kb.len() {
            16 => Gcm::A128(Box::new(Aes128Gcm::new_from_slice(&kb).map_err(|_| bad())?)),
            24 => Gcm::A192(Box::new(AesGcm::new_from_slice(&kb).map_err(|_| bad())?)),
            32 => Gcm::A256(Box::new(Aes256Gcm::new_from_slice(&kb).map_err(|_| bad())?)),
            _ => return Err(bad().into()),
        })
    }

    /// `plaintext`를 `nonce`로 봉한다(암호문 || 태그).
    pub(super) fn seal(
        &self,
        nonce: &[u8; NONCE_SIZE],
        plaintext: &[u8],
    ) -> Result<Vec<u8>, Box<dyn Error>> {
        let n = nonce.into();
        let r = match self {
            Gcm::A128(c) => c.encrypt(n, plaintext),
            Gcm::A192(c) => c.encrypt(n, plaintext),
            Gcm::A256(c) => c.encrypt(n, plaintext),
        };
        r.map_err(|_| "cipher: message too large for GCM".into())
    }

    /// 봉한 `sealed`를 연다. 인증 실패(변조, 다른 키)는 Go와 같은 글의 오류다.
    pub(super) fn open(&self, nonce: &[u8], sealed: &[u8]) -> Result<Vec<u8>, Box<dyn Error>> {
        let n: &[u8; NONCE_SIZE] = nonce.try_into().map_err(|_| "ciphertext too short")?;
        let n = n.into();
        let r = match self {
            Gcm::A128(c) => c.decrypt(n, sealed),
            Gcm::A192(c) => c.decrypt(n, sealed),
            Gcm::A256(c) => c.decrypt(n, sealed),
        };
        r.map_err(|_| "cipher: message authentication failed".into())
    }
}
