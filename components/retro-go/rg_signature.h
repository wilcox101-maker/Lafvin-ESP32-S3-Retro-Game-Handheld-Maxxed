#pragma once

#include <stdbool.h>
#include <stddef.h>

// Tells the owner's app list and firmware images from forged ones: ECDSA on P-256 with SHA-256 (docs/lafvin/signing.md).
// The public keys are in rg_signature_keys.h, made by tools/lafvin/sign_store_list.py header.

#define RG_SIGNATURE_MAX       72 // bytes, in DER
#define RG_SIGNATURE_LIST      "lafvin-retro-game app list 1\n" // in front of the signed bytes, so that a signature
#define RG_SIGNATURE_FIRMWARE  "lafvin-retro-game firmware 1\n" // for one purpose can't pass for another

typedef struct rg_signature_s rg_signature_t;

// False in a build made before the keys were: nothing is checked then
bool rg_signature_have_keys(void);
rg_signature_t *rg_signature_begin(const char *context); // NULL when out of memory
void rg_signature_add(rg_signature_t *s, const void *data, size_t size);
// True when one of the keys made it. Always frees s, which may be NULL.
bool rg_signature_end(rg_signature_t *s, const void *der, size_t der_size);
// A line of Base64. Returns the bytes in out, 0 when it is no signature.
size_t rg_signature_decode(void *out, size_t out_size, const char *text, size_t text_size);
