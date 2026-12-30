#include "rg_signature.h"
#ifndef RG_SIGNATURE_HOST_TEST
#include "config.h"
#endif

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(RG_TEST_KEYS)
#if defined(RG_PUBLIC_BUILD)
#error "A public build must not trust test keys"
#endif
#include RG_TEST_KEYS
#define HAVE_KEYS 1
#elif __has_include("rg_signature_keys.h")
#include "rg_signature_keys.h"
#define HAVE_KEYS 1
#elif defined(RG_PUBLIC_BUILD)
#error "rg_signature_keys.h is missing: a public build has to check signatures (docs/lafvin/signing.md)"
#endif

#ifdef HAVE_KEYS
#include <mbedtls/base64.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>

struct rg_signature_s
{
    mbedtls_md_context_t md;
    bool ok;
};

bool rg_signature_have_keys(void)
{
    return true;
}

rg_signature_t *rg_signature_begin(const char *context)
{
    rg_signature_t *s = calloc(1, sizeof(*s));
    if (!s)
        return NULL;
    mbedtls_md_init(&s->md);
    s->ok = mbedtls_md_setup(&s->md, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0) == 0 && mbedtls_md_starts(&s->md) == 0;
    rg_signature_add(s, context, strlen(context));
    return s;
}

void rg_signature_add(rg_signature_t *s, const void *data, size_t size)
{
    s->ok = s->ok && mbedtls_md_update(&s->md, data, size) == 0;
}

bool rg_signature_end(rg_signature_t *s, const void *der, size_t der_size)
{
    unsigned char hash[32];
    bool good = false;
    if (!s)
        return false;
    const bool hashed = s->ok && mbedtls_md_finish(&s->md, hash) == 0;
    mbedtls_md_free(&s->md);
    free(s);
    for (int i = 0; hashed && der_size > 0 && !good && i < STORE_KEYS_COUNT; i++)
    {
        mbedtls_pk_context key;
        mbedtls_pk_init(&key);
        good = mbedtls_pk_parse_public_key(&key, store_keys[i], sizeof(store_keys[i])) == 0 &&
               mbedtls_pk_can_do(&key, MBEDTLS_PK_ECDSA) &&
               mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash), der, der_size) == 0;
        mbedtls_pk_free(&key);
    }
    return good;
}

size_t rg_signature_decode(void *out, size_t out_size, const char *text, size_t text_size)
{
    size_t size = 0;
    return mbedtls_base64_decode(out, out_size, &size, (const unsigned char *)text, text_size) == 0 ? size : 0;
}
#else
bool rg_signature_have_keys(void)
{
    return false;
}

rg_signature_t *rg_signature_begin(const char *context)
{
    return NULL;
}

void rg_signature_add(rg_signature_t *s, const void *data, size_t size)
{
}

bool rg_signature_end(rg_signature_t *s, const void *der, size_t der_size)
{
    return false;
}

size_t rg_signature_decode(void *out, size_t out_size, const char *text, size_t text_size)
{
    return 0;
}
#endif
