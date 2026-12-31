# Signed app list and signed firmware

A signature is a seal that only the owner's private key can make. A kit that knows the matching public key can tell the owner's
[app list](apps.md#the-list) and firmware from forged ones, even if someone takes over the web site or the GitHub account.

**State:** the app list is signed (since number 1). GitHub's check and the site's check refuse a list that isn't. Firmware from
build .20 on checks the list and firmware images; images are signed since
1.0.20-beta. On the kit, signed lists and signed images are accepted; refusing a forged one has only run in the chip emulator.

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

## Signing the list, after each change of it

    python tools/lafvin/sign_store_list.py sign --key "$HOME\Lafvin-keys\lafvin-store-main-PRIVATE.pem"

It checks the list and every app file, shows what is new, changed or gone since the last signed list, and asks for a yes and the
passphrase. Then commit `apps.json`, `apps.json.sig` and `apps.json.signed` together. **Read what it shows**: the signature says
that you stand behind those apps.

## Signing a firmware image, before each release

    python tools/lafvin/sign_store_list.py sign-image --key "$HOME\Lafvin-keys\lafvin-store-main-PRIVATE.pem" the-image.img

It shows the image's name, version, build time and SHA-256 and asks for a yes. **Compare that SHA-256 with the one from the build.** The
signature goes into empty space at the end of the file, which keeps its size. The SHA-256 of the file changes, so publish the one that is
shown last. `verify-image the-image.img` checks a signed one and needs no private key.

## What it protects against, and what not

| Someone who | can still |
|---|---|
| changes the site, or the list or a release on GitHub | make kits keep what they have; not add or change an app or a firmware |
| plays back an older signed list | not fool a kit that has seen a newer one; fool one that has seen none |
| steals the private key and its passphrase | sign anything |
| gets a harmful app past the review | have it signed by the owner, so the review stays the real protection |
| offers an older signed firmware | have it installed if the user says yes; the kit shows the version first |
| has the card or the kit in hand | do anything; none of this is meant against that |
| meets a kit on .19.1 or older | do all of it, because that firmware checks no signature |

F-Droid signs its index offline in the same way and builds the public key into its client
([security model](https://f-droid.org/docs/Security_Model/)).

## The list's format, for the firmware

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

## The image's format, for the firmware

An image ends with 256 bytes (`tools/mkfw.py`), and only the first 100 were in use. Now, counted from the start of those 256:

| Bytes | What |
|---|---|
| 0-99 | as before: `RG_IMG_0`, name, version, target, time, CRC-32 |
| 100-103 | `SIG1` in a signed image, `FF FF FF FF` in an unsigned one |
| 104 | length of the signature, 8 to 72 |
| 105... | the signature: ECDSA, P-256, SHA-256, in DER, with the same keys as for the list |
| the rest | `FF` |

**What is signed:** the 29 bytes `lafvin-retro-game firmware 1\n`, everything before the 256 bytes, and bytes 0-99 of them, so the version and
the target are covered too. Older firmware reads bytes 0-99 only and installs a signed image as before.

What a kit has to do, before it writes anything to flash:

1. **A signature that is there but wrong, or anything else in bytes 100-255: refuse**, wherever the image comes from.
2. **No signature, over Wi-Fi: refuse.** A download that fails either check is deleted, so that it isn't found on the card later.
3. **No signature, from the card: ask**, with No chosen. A user may build their own firmware.
4. A lower version or build time than the running one: say so in the question.

## Both

`sign_store_list.py header FILE.h` writes the two public keys as C (91 bytes each, DER). The keys in a release must be those in
`store/keys`: make the header anew in CI and compare. A build with test keys must be the emulator's only.
`tools/tests/test_sign_store_list.py --vectors FOLDER` writes good and bad lists and images, and the header for
their keys, made fresh each time. Every `*good*` has to pass and every `bad-*` has to be refused.
