#pragma once
// Mbed TLS 3.6.7, crypto only. TLS remains Android's validated HTTPS transport.
// Upstream archive SHA256: a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
// https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.7
#define MBEDTLS_AES_C
#define MBEDTLS_ASN1_PARSE_C
#define MBEDTLS_ASN1_WRITE_C
#define MBEDTLS_BASE64_C
#define MBEDTLS_BIGNUM_C
#define MBEDTLS_CIPHER_C
#define MBEDTLS_GCM_C
#define MBEDTLS_MD_C
#define MBEDTLS_OID_C
#define MBEDTLS_PK_C
#define MBEDTLS_PK_PARSE_C
#define MBEDTLS_RSA_C
#define MBEDTLS_PKCS1_V15
#define MBEDTLS_PKCS1_V21
#define MBEDTLS_SHA1_C
#define MBEDTLS_SHA256_C
// SHA-1 is used ONLY for the existing PHP 8.3 RSA-OAEP key wrap. Server
// signatures and all bindings use SHA-256; payloads use AES-256-GCM.
