# The signed app list

A signature is a seal that only the owner's private key can make. A kit that knows the matching public key can tell the owner's
[app list](apps.md#the-list) from a forged one, even if someone takes over the web site or the GitHub account.

**State:** the signing command, GitHub's check and the site's check are ready and tested on a PC. The keys don't exist yet, so
the list isn't signed, and no firmware checks a signature yet.

## Making the keys, once

On the owner's own computer, in a copy of this repository. It needs Python 3 and Git for Windows, whose OpenSSL is used.

    python tools/lafvin/sign_store_list.py new-key "%USERPROFILE%\Lafvin-keys"        (in PowerShell: "$HOME\Lafvin-keys")

It makes two keys, *main* and *spare*, and asks for a passphrase for each. The two private files stay in that folder; the
command refuses a folder inside the repository. It also writes two **public** files to `store/keys`; those get committed.

- Move the spare private key to a USB stick and keep it somewhere else. If the main one is lost, the spare signs, and every kit
  accepts it without new firmware.
- Write both passphrases on paper. Nobody can bring back a lost one.
- Never send a private key or a passphrase to anyone, and never paste one in a chat. Nobody needs it to help you.
- If a private key is **stolen**, sign nothing new with it, and make a new firmware with new keys. Old firmware goes on trusting the old key.

## Signing, after each change of the list

    python tools/lafvin/sign_store_list.py sign --key "$HOME\Lafvin-keys\lafvin-store-main-PRIVATE.pem"

It checks the list and every app file, shows what is new, changed or gone since the last signed list, and asks for a yes and the
passphrase. Then commit `apps.json`, `apps.json.sig` and `apps.json.signed` together. **Read what it shows**: the signature says
that you stand behind those apps.

## What it protects against, and what not

| Someone who | can still |
|---|---|
| changes the site, or the list on GitHub | make kits keep their old list; not add or change an app |
| plays back an older signed list | not fool a kit that has seen a newer one; fool one that has seen none |
| steals the private key and its passphrase | sign anything |
| gets a harmful app past the review | have it signed by the owner, so the review stays the real protection |
| takes over the GitHub account | **publish a false firmware**: the kit's firmware update has a checksum, but no signature |

F-Droid signs its index offline in the same way and builds the public key into its client
([security model](https://f-droid.org/docs/Security_Model/)).

## The format, for the firmware

- `apps.json` has a field `"number"`, a whole number from 1 to 2147483647 that goes up with every signed list. Firmware without this
  check ignores the field, so older kits go on reading the list.
- `apps.json.sig` lies beside it, at the list's address with `.sig` added: one line of Base64, at most 128 bytes. Decoded, it is an ECDSA signature
  on the curve P-256 (secp256r1) with SHA-256, in ASN.1 DER (70 to 72 bytes). Mbed TLS 3.6 in ESP-IDF 5.3 has this; it has no Ed25519.
- **What is signed:** the 29 bytes `lafvin-retro-game app list 1\n`, followed by the bytes of `apps.json` exactly as they came. Without that text in
  front, a signature made for another purpose could be passed off as one for a list.

What a kit has to do, in this order:

1. Read both files, each with its size limit. Hash the text above and the raw list, and try the main and then the spare key
   (`mbedtls_pk_parse_public_key`, `mbedtls_pk_verify` with `MBEDTLS_MD_SHA256`). **Only then parse the JSON.**
2. If the signature is missing or wrong, go on to the second address. If that fails too, keep the old list and say so. The two files can be
   a few minutes apart right after a change, so the message should say to try again later.
3. Refuse a list whose number is missing or lower than the highest one accepted so far. The same number is fine. Keep that number outside
   the list's own file.
4. A list from `source.txt` is the user's own choice: it needs no signature, isn't compared by number, and is shown as unsigned.

`sign_store_list.py header FILE.h` writes the two public keys as C (91 bytes each, DER). The keys in a release must be those in
`store/keys`: make the header anew in CI and compare. A build with test keys must be the emulator's only.
`tools/tests/test_sign_store_list.py --vectors FOLDER` writes good and bad lists with their signatures, and the header for
their keys, made fresh each time. Every `*-good*` has to pass and every `bad-*` has to be refused.
