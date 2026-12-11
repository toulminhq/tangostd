#define _POSIX_C_SOURCE 200809L
#include <tangostd/crypto.h>

/* Funcs — crypto 패키지의 TANGO 호출 함수 (Encrypt, Decrypt, GenerateOTP, VerifyOTP, HashToken) */
static const toulmin_func_entry entries[] = {
    {"Encrypt", NULL, tangostd_crypto_encrypt, "\n"
                                               "in:\n"
                                               "  plaintext: string\n"
                                               "  key: string\n"
                                               "out:\n"
                                               "  ciphertext: string\n"},
    {"Decrypt", NULL, tangostd_crypto_decrypt, "\n"
                                               "in:\n"
                                               "  ciphertext: string\n"
                                               "  key: string\n"
                                               "out:\n"
                                               "  plaintext: string\n"},
    {"GenerateOTP", NULL, tangostd_crypto_generate_otp, "\n"
                                                        "in:\n"
                                                        "  issuer: string\n"
                                                        "  account-name: string\n"
                                                        "out:\n"
                                                        "  secret: string\n"
                                                        "  url: string\n"},
    {"VerifyOTP", tangostd_crypto_verify_otp, NULL, "\n"
                                                    "in:\n"
                                                    "  code: string\n"
                                                    "  secret: string\n"},
    {"HashToken", NULL, tangostd_crypto_hash_token, "\n"
                                                    "in:\n"
                                                    "  token: string\n"
                                                    "out:\n"
                                                    "  hash: string\n"},
};

const toulmin_registry tangostd_crypto_funcs = {entries, sizeof entries / sizeof entries[0]};
