# SharkSSL ESP32-S3 cryptography (GCC) {#port_esp32s3_gcc}

<!--
     ____             _________                __                _
    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
                                                       /____/

                 SharkSSL Embedded SSL/TLS Stack
 ***************************************************************************
   PROGRAM MODULE

   $Id: README.md 7195 2026-12-15 01:44:42Z wini $

   COPYRIGHT:  Real Time Logic LLC, 2026

   This software is copyrighted by and is the sole property of Real
   Time Logic LLC.  All rights, title, ownership, or other interests in
   the software remain the property of Real Time Logic LLC.  This
   software may only be used in accordance with the terms and
   conditions stipulated in the corresponding license agreement under
   which the software has been supplied.  Any unauthorized use,
   duplication, transmission, distribution, or disclosure of this
   software is expressly forbidden.

   This Copyright notice may not be removed or modified without prior
   written consent of Real Time Logic LLC.

   Real Time Logic LLC. reserves the right to modify this software
   without notice.

               http://www.realtimelogic.com
               http://www.sharkssl.com
 ***************************************************************************
-->

On the ESP32-S3, SharkSSL can use hardware for hashing and AES. Xtensa
assembly routines cover BigInt, elliptic curves and post-quantum
cryptography (PQC). Both options use the standard SharkSSL API.

See \ref shark_basics_crypto for encryption, hashes, key exchange and
signatures. For the arithmetic and build terms in the tables, see \ref shark_accel_terms.

## Requirements

- A little-endian ESP32-S3 Xtensa target with matching C and assembly settings.
- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/index.html) 6.1, Espressif's development framework, for the peripheral adapters. Enable
  `CONFIG_MBEDTLS_HARDWARE_SHA=y` for hashing and
  `CONFIG_MBEDTLS_HARDWARE_AES=y` for AES.
- A normal ESP-IDF application when using AES. Do not select
  `CONFIG_APP_BUILD_TYPE_PURE_RAM_APP`: the adapter requires DMA allocations.
- The corresponding native SharkSSL algorithms enabled in the application.
  PSA consumer TLS uses its selected PSA provider instead of these native hooks.

## Build integration

Keep the normal SharkSSL C sources. Add the files for the options you need
and apply the same feature definitions to all SharkSSL translation units.
Compile uppercase `.S` files through the compiler driver so they are
preprocessed. Paths in the table are relative to this directory.

| Operation | Additional file | Switch set to `1` |
| --- | --- | --- |
| BigInt word operations, multiplication and Montgomery product | `SharkSslBigInt_ESP32S3.S` | `SHARKSSL_OPTIMIZED_BIGINT_ASM` |
| P-256 or P-384 field arithmetic | `SharkSslBigInt_ESP32S3.S` | `SHARKSSL_ECC_P256_ASM` or `SHARKSSL_ECC_P384_ASM` |
| X25519 field multiplication, squaring and ladder operations | `SharkSslX25519_ESP32S3.S` | `SHARKSSL_X25519_DEDICATED`, `SHARKSSL_X25519_ASM` |
| SHA-1 | `SharkSslSha1_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_SHA1` |
| SHA-256 | `SharkSslSha256_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_SHA256` |
| SHA-384 | `SharkSslSha384_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_SHA384` |
| SHA-512 | `SharkSslSha512_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_SHA512` |
| AES-CBC | `SharkSslAes_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_AES_CBC` |
| AES block encryption/decryption | `SharkSslAes_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_AES_ECB` |
| AES-GCM | `SharkSslAes_ESP32S3.c` | `SHARKSSL_ESP32S3_HW_GCM` |
| SHA-3/SHAKE | `SharkSslKeccak_ESP32S3.S` | `SHARKSSL_OPTIMIZED_KECCAK_ASM` |
| ML-KEM polynomial multiplication and accumulation | `SharkSslMLKEM_ESP32S3.S` | `SHARKSSL_OPTIMIZED_MLKEM_ASM` |
| ML-DSA forward and inverse transforms | `SharkSslMLDSA_ESP32S3.S` | `SHARKSSL_MLDSA_S3_ASM` |

Link `SharkSslBigInt_ESP32S3.S` once when selecting any of its operations.
The P-256 and P-384 switches select field multiplication, squaring and
modular reduction independently of the BigInt switch. Enable the
corresponding curve in SharkSSL.

On the ESP-IDF ESP32-S3 target, products and squares use the processor
instruction extensions (PIE). Each vector instruction accumulates eight
16-bit products. Both curves use a fixed sequence of instructions and
memory accesses. Run this backend in task context so ESP-IDF can manage
the PIE registers across context switches. Builds outside ESP-IDF use
the scalar Xtensa multiply-accumulate kernel and the same field reduction.
Custom build rules must pass the same ESP-IDF target definitions to C
and preprocessed assembly.

Compile `SharkSslAes_ESP32S3.c` once, even when selecting several AES options.
The headers in this directory declare internal adapter hooks; application
code should continue using the public SharkSSL interfaces.

## Configuration

Each option above accepts `0` or `1` and defaults to `0`. Enable the required
algorithm as well as its hardware or assembly selector. For example,
SHA-512 needs `SHARKSSL_USE_SHA_512=1`. SHA-1 requires `SHARKSSL_USE_SHA1=1`
and remains disabled by default; enable it only for an application or
compatibility requirement that needs it.

### Hashing

The SHA adapters preserve the native context layout, partial updates,
context copying, padding and HMAC behavior. Complete blocks in one update
share a peripheral lock and state transfer. Unaligned input is copied to
aligned temporary storage, which is cleared before return.

Keep `SHARKSSL_OPTIMIZED_SHA256_ASM=0` when selecting the SHA-256 peripheral.
For the SHA-384 or SHA-512 peripheral, keep
`SHARKSSL_OPTIMIZED_SHA384_ASM=0`. Each hash has its own peripheral selector.

### AES-CBC and block operations

The CBC adapter uses hardware for AES-128/256 calls of at least 256 bytes
when input and output are separate, nonoverlapping, word-aligned,
DMA-capable buffers. Smaller, unaligned, in-place and AES-192 calls use the
software CBC loop. On a driver error, the adapter recomputes from the
unchanged input and IV in software.

The independent ECB selector enables hardware for single-block AES-128/256
encryption and decryption. It copies each block to aligned temporary storage
and clears that storage after use. AES-192 retains the software path.
Enabling ECB also affects software CBC fallback calls that invoke the
public block operation.

The adapter retains the raw AES key beside the software schedule and clears
it in `SharkSslAesCtx_destructor`.

### AES-GCM

The GCM selector is independent of the CBC and ECB options. For AES-128/256
messages of at least 256 bytes, it uses the DMA peripheral for AES-CTR while
retaining SharkSSL's fixed-access software GHASH.

Separate, nonoverlapping, word-aligned DMA buffers can be used directly.
In-place, unaligned or non-DMA buffers require two temporary DMA buffers,
each as large as the message. The adapter copies the result back after the
driver call succeeds. Allocation or driver failure falls back to software
using the unchanged input. Smaller messages and AES-192 use the native
software path. The GCM destructor clears the retained raw key.

### Post-quantum cryptography

Set `SHARKSSL_ENABLE_PQC=1`, then select Keccak and ML-KEM assembly
independently with the options in the table. Keccak uses Xtensa LX7 integer
instructions for SHA-3/SHAKE. ML-KEM uses assembly for polynomial
multiplication and accumulation; the forward and inverse number-theoretic
transforms remain in C. Keep the shared assembly include files in their
supplied relative locations.

#### ML-DSA transforms

Compile `SharkSslCryptoMLDSA.c`, `SharkSslCryptoMLKEM.c` and
`SharkSslMLDSA_ESP32S3.S`. Define `SHARKSSL_USE_MLDSA=1` and
`SHARKSSL_MLDSA_S3_ASM=1` for the SharkSSL build. The assembly selector
defaults to 0. It accelerates the forward and inverse number-theoretic
transforms for native ML-DSA-44, ML-DSA-65 and ML-DSA-87 on the
little-endian ESP32-S3. The Xtensa LX7 code uses fixed memory access
patterns and supports the windowed and CALL0 ABIs. The Keccak assembly
selector works independently of the transform selector.

## Behavior and limitations

The hardware selectors cover SHA-1, SHA-256, SHA-384, SHA-512 and AES-128/256
CBC, ECB and GCM. AES-192 uses software. Native CTR and CCM retain their
native implementations; the ESP-IDF CTR driver uses a different counter
byte order from SharkSSL's native CTR API.

This port supplies no MPI, ECC or ChaCha20/Poly1305 peripheral adapter.
The eFuse-key HMAC and digital-signature peripherals do not replace
SharkSSL's arbitrary-key HMAC or RSA APIs.

The native random generator remains SHA-256 Hash_DRBG. Supply hardware
entropy through `sharkssl_entropyEx` and follow the
[random-generator configuration](@ref shark_config_rng) for initialization
and seed requirements. PSA consumers use their provider's random generator.

The AES block API, CBC, CTR and CCM use `SharkSslAesCtx`. These application
APIs do not add TLS cipher suites. SharkSSL TLS uses AES-GCM or
ChaCha20-Poly1305 for record protection.
