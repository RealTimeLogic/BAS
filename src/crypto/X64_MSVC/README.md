# SharkSSL 64-bit x86 cryptography (MSVC) {#port_x64_msvc}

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

   $Id: README.md 7263 2026-12-27 21:27:23Z gianluca $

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

MSVC builds for x64 can accelerate AES, ChaCha20-Poly1305,
SHA-2, SHA-3/SHAKE, ML-KEM, ML-DSA, X25519, P-256, P-384, Ed25519 in
composite signatures and BigInt operations. Your application keeps the
same SharkSSL API.

See \ref shark_basics_crypto for encryption, hashes, key exchange and
signatures. For the arithmetic and build terms in the tables, see \ref shark_accel_terms.

## Requirements

- Target the **Windows x64** application binary interface (ABI). Use objects
  from this directory only with a matching application and compiler target.
- Keep common C and feature probes compiled for the oldest supported CPU.
  Global AVX, AVX2, BMI2 or ADX compiler options can bypass runtime fallback.
- Enable the required algorithms in the application configuration. Optimization
  switches select implementations; they do not enable disabled algorithms.
- Enable MASM in Visual Studio Build Customizations and select **x64**.

## Build integration

Keep `src/crypto/X64` alongside `X64_MSVC`. The GCC, Clang and MSVC builds
share the x64 headers and assembly includes in this directory.

Keep the normal SharkSSL C sources, including `SharkSslCrypto.c`,
`SharkSslBigInt.c` and `SharkSslECC.c` when elliptic curves are enabled.
Add the files for each selected row and set its switches to `1`.
Include each shared CPU-feature probe only once.

| Operation | Switches | Additional files |
| --- | --- | --- |
| AES-GCM and GHASH | `SHARKSSL_OPTIMIZED_GCM_ASM`, `SHARKSSL_OPTIMIZED_GHASH_ASM` | `SharkSslCrypto_X64.asm`, `SharkSslCrypto_X64_CPUID.c` |
| AES block API, CBC, CTR, CCM | `SHARKSSL_OPTIMIZED_AES_ASM` | `SharkSslAes_X64.asm` |
| ChaCha20 | `SHARKSSL_OPTIMIZED_CHACHA_ASM` | `SharkSslCrypto_X64_AVX2.asm`, `SharkSslCrypto_X64_CPUID.c` |
| Poly1305 | `SHARKSSL_OPTIMIZED_POLY1305_ASM` | `SharkSslCrypto_X64_Poly1305.asm`, `SharkSslCrypto_X64_CPUID.c` |
| SHA-3 and SHAKE for ML-KEM and ML-DSA | `SHARKSSL_OPTIMIZED_KECCAK_ASM` | `SharkSslKeccak_X64.asm` |
| ML-KEM polynomial operations and sampling | `SHARKSSL_OPTIMIZED_MLKEM_ASM` | `SharkSslMLKEM_X64.asm`, `SharkSslCrypto_X64_CPUID.c` |
| ML-DSA transforms, matrix operations, polynomial products and signing masks | `SHARKSSL_OPTIMIZED_MLDSA_ASM` | `SharkSslMLDSA_X64.asm`, `SharkSslCrypto_X64_CPUID.c` |
| SHA-256 | `SHARKSSL_OPTIMIZED_SHA256_ASM` | `SharkSslSha256_X64.asm` |
| X25519 | `SHARKSSL_X25519_ASM_HOOK` | `SharkSslX25519_X64.asm`, `SharkSslX25519_X64_Adapter.c` |
| VAES AES-GCM | `SHARKSSL_OPTIMIZED_GCM_VAES_ASM` plus both GCM/GHASH switches | AES-GCM files above plus `SharkSslCrypto_X64_VAES.asm`, `SharkSslCrypto_X64_VAES_CPUID.c` |
| SHA-384 and SHA-512 | `SHARKSSL_OPTIMIZED_SHA384_ASM` | `SharkSslSha512_X64.asm` |
| P-256 field, order and point arithmetic | `SHARKSSL_ECC_P256_ASM` | `SharkSslP256_X64.asm` |
| P-384 field arithmetic | `SHARKSSL_ECC_P384_ASM` | `SharkSslP384_X64.asm` |
| BigInt operations | `SHARKSSL_OPTIMIZED_BIGINT_ASM` | `SharkSslBigInt_X64.asm` |

For ML-DSA-44, -65 and -87, set `SHARKSSL_USE_MLDSA=1` and
`SHARKSSL_OPTIMIZED_MLDSA_ASM=1`. Compile `SharkSslCryptoMLDSA.c` and
`SharkSslCryptoMLKEM.c`, then link the files in the ML-DSA row above.
`SharkSslCryptoMLKEM.c` provides the shared Keccak implementation. Keep
`SharkSslMLDSAMatrix_X64.h` and `SharkSslKeccak4_X64.h` in `src/crypto/X64`.
Add `src/crypto/X64` to the MASM include path for `SharkSslMLDSA_X64.inc`
and `SharkSslMLDSAKeccak4_X64.inc`.

For ML-KEM, enable `SHARKSSL_USE_MLKEM=1` and `SHARKSSL_OPTIMIZED_MLKEM_ASM=1`.
The AVX2 backend accelerates the forward and inverse transforms, polynomial
products and accumulation, public matrix expansion and noise sampling for
eta = 2. ML-KEM and ML-DSA share `SharkSslKeccak4_X64.h` for parallel SHAKE128.
Add `src/crypto/X64` to the MASM include path for `SharkSslMLKEM_X64.inc`.

The single-state Keccak permutation checks for BMI1 and BMI2 at runtime.
It uses `ANDN` and `RORX` when both are available and baseline x64 integer
instructions otherwise. Both paths use SSE2 to clear the 200-byte scratch
space. Set `SHARKSSL_OPTIMIZED_KECCAK_ASM=0` for the C permutation.
Add `src/crypto/X64` to the MASM include path for `SharkSslKeccak_X64.inc`.
For post-quantum key exchange in TLS, enable `SHARKSSL_ENABLE_PQC=1`.

The X25519 adapter needs `src`, `inc` and the selected target configuration
directory on its include path. Compile C adapters with the same SharkSSL
configuration as the library. Link the selected objects into the application.

Run the following from this directory in an x64 Native Tools
Command Prompt to assemble the AES-GCM object with the default AES layout:

```bat
rem Compile the corresponding C sources with both GCM/GHASH switches enabled.
ml64 /nologo /c SharkSslCrypto_X64.asm
```

Use the same assembler for the other selected files. MASM does not read
`SharkSSL_cfg.h`; put feature switches in the C compiler settings as
`NAME=1`. AES layout definitions belong in the MASM settings.

## Configuration

### Algorithm and layout selection

The optimization switches accept integer `0` or `1`; the
`SHARKSSL_OPTIMIZED_*` switches in the table default to `0`. An undefined
or zero `SHARKSSL_X25519_ASM_HOOK` keeps the C X25519 path.
Enable GCM and GHASH together. VAES, where available, also needs the
AES-NI GCM files for fallback and partial-block processing.
The eight-block AES-NI loop authenticates ciphertext with PCLMULQDQ.
Encryption reads the previous output group. Decryption reads the current
input group before overwriting it, including for in-place operations.

Keep the private header [SharkSslAesGcm_X64.h](../X64/SharkSslAesGcm_X64.h)
with the sources when building `SharkSslCrypto.c`. For one-shot AES-NI GCM
with 0 to 16 bytes of AAD, it reuses the eight GHASH powers prepared at key
setup. For payloads up to 96 bytes, one reduction covers the AAD, ciphertext
and lengths. With AVX2 and OS support for YMM state, the dispatcher sends
each complete 128-byte group to `sharkssl_x86_64_gcm_bulk`. Rebuild
`SharkSslCrypto.c` and `SharkSslCrypto_X64.asm` together. The kernel uses
AVX2 for key and GHASH preparation, then 128-bit AES-NI rounds. It clears
416 bytes of scratch space on return. The AES-NI fallback still handles
CPUs without AVX2 and partial groups. Larger AAD, streaming, VAES and
software paths are unchanged.

Use the same AES context layout in C and every AES-GCM assembly object:

| Largest enabled AES key | `SHARKSSL_GCM_M0` byte offset |
| --- | ---: |
| AES-256, or any build with `SHARKSSL_NOPACK=1` | 244 |
| AES-192, with AES-256 disabled and `SHARKSSL_NOPACK=0` | 212 |
| AES-128 only, with `SHARKSSL_NOPACK=0` | 180 |

The integer switches `SHARKSSL_USE_AES_128`, `SHARKSSL_USE_AES_192` and
`SHARKSSL_USE_AES_256` select key sizes and default to `1`, `0` and `1`.
The default algorithms enable AES-128 and AES-256, disable AES-192 and use
`SHARKSSL_NOPACK=0`. Rebuild C and assembly after changing this layout.
The separate AES block object needs no `SHARKSSL_GCM_M0` definition.
Do not combine `SHARKSSL_OPTIMIZED_AES_ASM` with
`SHARKSSL_PSA_CONSUMER_STANDALONE_AES`.

### SHA-384 and SHA-512

Rebuild `SharkSslCrypto.c` and `SharkSslSha512_X64.asm` together when
enabling `SHARKSSL_OPTIMIZED_SHA384_ASM`. One call processes all contiguous
128-byte blocks. The Win64 kernel saves the nonvolatile registers once,
expands two words at a time in XMM registers and uses BMI2 rotations.
The 128-byte schedule normally occupies the hash buffer at offset 80.
The C compiler checks the offset. The kernel reads each pair before
reusing its storage and clears the schedule on return.

With both hashes enabled, HMAC compresses its key pads directly.
The inner digest stays in the hash buffer while the outer pad supplies
the schedule space for its own compression. The caller's input is read-only.

The CPU probe checks OSXSAVE before reading XCR0. Keep the C compiler
target compatible with the oldest processor you support so that the
fallback also runs on machines without AVX or BMI2.

### ChaCha20-Poly1305

Enable both `SHARKSSL_OPTIMIZED_CHACHA_ASM` and `SHARKSSL_OPTIMIZED_POLY1305_ASM`
with the native ChaCha20 and Poly1305 algorithms for the combined x64 path.
Rebuild `SharkSslCrypto_X64_AVX2.asm` with the C sources. That object now
provides `sharkssl_ccp_tag_x64`. Include `src/crypto/SharkSslChaChaPoly.h`
and `src/crypto/X64/SharkSslChaChaPoly_X64.h` when packaging the sources.

Native TLS records and the SharkSSL PSA provider's single-part AEAD calls
share the same record operation. The multipart PSA interface and standalone
cipher APIs retain their existing implementations. The combined path uses
scalar x64 Poly1305 and checks CPU and OS support before executing AVX2.
For long records, it overlaps authentication with groups of eight ChaCha
blocks. Without AVX2 it uses portable ChaCha20 and the scalar x64 MAC.

Native TLS decryption uses an optional private buffer of up to 16 KiB in
multiples of 512 bytes. Plaintext is released only after authentication.
With `SHARKSSL_CRYPTO_USE_HEAP=0` or if allocation fails, the native path
authenticates before decrypting in a second pass.

Rebuild the SharkSSL PSA provider including `SharkSslPSAAead.c` and
`SharkSslPSAKeys.c` together. With both x64 backends enabled, single-part
ChaCha20-Poly1305 needs no record-sized heap allocation. A fixed stack
buffer stages up to 1024 payload bytes plus the tag. For larger records
the same storage holds a streaming context. Decryption authenticates the
entire ciphertext before checking key revocation and writing plaintext.
Encryption uses the combined implementation after the key check, except
when it must first consume AAD that overlaps the destination. Partial
input/output overlaps are handled after all checks have succeeded.
Sensitive temporary storage is cleared before return.

One volatile software key with an exact ChaCha20-Poly1305 policy can use
an atomic key ID to track revocation. Acquisition and key copying take
place under the store mutex. The final atomic exchange checks revocation
before publishing output. Concurrent calls, persistent keys and wildcard
policies use the general tracked key path, which may allocate a reference.
No extra key material is retained between calls.

### ML-DSA

Keep `SharkSslMLDSA512_X64.h` and its C include file
`SharkSslMLDSAKeccak_X64.inc` with the other private headers in
`src/crypto/X64`. MSVC 2019 and later can compile the AVX-512
kernels with the baseline x64 target. Set `SHARKSSL_MLDSA_AVX512=0`
when compiling `SharkSslCryptoMLDSA.c` to omit them.

On an AVX2 system, SharkSSL selects AVX-512 for the forward and inverse
transforms, polynomial products, cached matrix rows and Keccak
when the CPU supports AVX-512F and AVX-512VL and the operating system
saves the ZMM and mask registers. Otherwise these operations use AVX2.
Without AVX2 support, SharkSSL uses C.

For [native signing](@ref shark_config_mldsa_sign) or
[PSA signing](@ref shark_psa_mldsa_signatures), enable the corresponding
signing option separately. Both paths can use four-way SHAKE256 to
generate masks while computing the challenge for the current attempt.

By default, SharkSSL multiplies each matrix row as it expands it.
Set \ref SHARKSSL_MLDSA_SIGN_CACHE_MATRIX to `1` to reuse the expanded
matrix across attempts within one signing call. With this setting, AVX-512
expands the matrix with eight Keccak lanes. AVX2 uses four lanes.

### X25519

Set `SHARKSSL_USE_ECC`, `SHARKSSL_ECC_USE_CURVE25519` and
`SHARKSSL_X25519_DEDICATED` to `1`. Use 32-bit BigInt words, and leave
`SHARKSSL_X25519_ASM` undefined or `0`; this port uses
`SHARKSSL_X25519_ASM_HOOK` instead. Use the public key-exchange API, which
retains scalar clamping and zero-secret rejection.

With `SHARKSSL_X25519_ASM_HOOK=1`, select the table for the base point
`u = 9` with `SHARKSSL_X25519_FIXED_BASE`.

| Value | Public key calculation | Table |
|---|---|---:|
| 0 | Montgomery ladder | None |
| 1 | Edwards comb, four columns | 6 KiB |
| 2 (default) | Edwards comb, six columns | 18 KiB |

The adapter includes the selected table from `../X64/SharkSslX25519_X64.h`.
Keep this header with the sources. The comb reads every entry in each
column. Other input points use the ladder. Without AVX2 or OS support
for XMM and YMM state the ladder also handles the base point.

For `SharkSSLPSA.vcxproj` use `/p:SharkSslX25519FixedBase=0` with
`DebugAsm` or `ReleaseAsm` on x64. For a separate build pass
`/DSHARKSSL_X25519_FIXED_BASE=0` to both `cl` and `ml64` to omit the
table and comb code.

### Ed25519

The Ed25519 component of composite signatures shares the X25519 comb
and field operations. Keep `../X64/SharkSslEd25519_X64.h` with the sources
and rebuild the X25519 adapter and assembly together. No second table
is required. Both table sizes work. Selecting the ladder alone leaves
Ed25519 on its portable path.

Key generation and signing use the fixed table scan. Verification
checks that the public key belongs to the prime-order subgroup and
compares the canonical encoding of the computed point with R. The
subgroup check and the signature check share successive doublings of
the public key. Only verification uses the signed digits of the public
scalars to select additions.

### BigInt and prime-field arithmetic

`SHARKSSL_OPTIMIZED_BIGINT_ASM=1` selects `SharkSslBigInt_X64.asm` for
addition, subtraction, right shift, multiplication and Montgomery reduction.
The processor probe selects BMI2 and ADX for groups of eight 64-bit
products. Short rows and older processors use baseline x64 instructions.
Keep `SHARKSSL_OPTIMIZED_BIGINT_WORD_ASM=0` when using this backend.

For RSA, allow 512 bytes of stack for a temporary buffer in addition
to the normal call frames. The backend reserves this buffer when both
operands and the modulus have the same width, from 512 to 4096 bits
in steps of 512 bits. On CPUs with BMI2 and ADX, one assembly routine
multiplies or squares the operands and performs Montgomery reduction
before converting the result back to 32-bit words. It clears the buffer
before returning. CPUs that lack BMI2 or ADX use the standard
x64 multiplication and reduction routines.

P-256 and P-384 assembly can be selected independently of each other and of
BigInt. Enable the matching `SHARKSSL_ECC_USE_SECP256R1` or
`SHARKSSL_ECC_USE_SECP384R1` algorithm. Link each enabled object even if
the CPU will use the C fallback.

With `SHARKSSL_ECC_P256_ASM=1` and the full footprint, processors with
BMI2 and ADX run complete P-256 point multiplications in assembly.
Coordinates stay in Montgomery form in four 64-bit words. Temporaries
live in a stack buffer that the C caller erases. Allow about 2.6 KiB of
stack for ECDH and signature verification in addition to the caller.

The fixed-base comb for key generation and signing uses six columns
44 bits apart, split into four groups of 32 affine points. It performs
11 point doublings and 44 mixed additions. Each digit scans all entries
of its group, with AVX2 when the operating system enables YMM state and
with SSE2 otherwise. Processors with BMI2 but without ADX evaluate four
groups of 13 columns with 13 point doublings. Set
`SHARKSSL_ECC_P256_COMB_SPLIT=0` to omit both comb tables and save
12,288 bytes of read-only data. This selects the 52-column comb.
With mandatory point validation and the default four-bit ECDH window,
omitting the doubled points saves 864 bytes of temporary storage.

Other base points, as in ECDH, use signed odd five-bit digits of k or
n - k with a table of 16 Jacobian points computed for each call. Every
entry is read for each digit. Neither multiplication meets equal,
opposite or infinite intermediate points.

Interleaved P-256 ECDSA verification is enabled by default with the
P-256 backend. With BMI2 and ADX it combines width-5 signed digits for
the public key with width-8 digits for the generator, and it compares r
with X/Z^2 without an inversion. Set `SHARKSSL_ECC_P256_FAST_VERIFY=0`
to omit the 4,032-byte generator table and the 4,096-byte table of the
BMI2 and ADX verifier. Only verification uses public scalar digits
as table indices. Private scalar multiplication scans the full tables.

With mandatory point validation and the full-size P-384 backend,
ECDH scans the entire table of odd multiples for each digit. SSE2
reads twelve words per coordinate. At the default four-bit window,
omitting the doubled points reduces temporary storage from 3,364 to
2,068 bytes. Set `SHARKSSL_ECC_P384_WINDOW_STACK=1` to allocate
this buffer on the stack.

With `SHARKSSL_ECC_P384_ASM=1`, interleaved P-384 ECDSA verification
is enabled by default. It uses a 2,976-byte generator table and about
3 KiB of temporary storage. The variable-time operations use public
verification inputs only. Signing and ECDH use separate paths.
Set `SHARKSSL_ECC_P384_FAST_VERIFY=0` to use the generic verifier.

With both P-256 and BigInt assembly enabled, the full-size backend
uses BMI2 Montgomery products for reduction modulo the P-256 order
up to 512 bits. Signing inverts the blinded scalar with a fixed number
of divsteps: ten batches of 60 in assembly with BMI2 and ADX, otherwise
25 batches of 30. The full-size PSA backend with SHA-256 assembly
reuses the two HMAC key pad states for each RFC 6979 key. All 64
candidates are processed before returning the first valid nonce.

## Behavior and limitations

### CPU selection

| Operation | Required capability | Fallback |
| --- | --- | --- |
| AES-GCM | SSSE3, AES-NI and PCLMULQDQ | Bitsliced C AES-GCM |
| AES block API | AES-NI | Bitsliced C AES |
| Standalone ChaCha20 and Poly1305 | AVX2 plus operating-system XMM/YMM state support | C |
| Combined ChaCha20-Poly1305 | AVX2 plus operating-system XMM/YMM state support | C ChaCha20 and scalar x64 Poly1305 |
| SHA-256 | SHA instructions, SSSE3 and SSE2 | C SHA-256 |
| VAES AES-GCM | VAES, VPCLMULQDQ, AVX2 and the AES-NI GCM capabilities | AES-NI GCM, then C |
| Single-state Keccak | BMI1 and BMI2 | Baseline x64 assembly |
| ML-KEM and ML-DSA polynomial operations | AVX2 and operating-system XMM/YMM support | C |
| X25519 fixed base | BMI2, ADX and AVX2 with OS support for XMM/YMM | X25519 ladder |
| X25519 ladder | BMI2 and ADX | C X25519 |
| Ed25519 fixed base and verification | BMI2, ADX and AVX2 with OS support for XMM/YMM | C Ed25519 |
| BigInt long products and Montgomery reduction | BMI2 and ADX | Baseline x64 assembly |
| SHA-384 and SHA-512 | BMI2, SSSE3 and AVX with OS support for XMM/YMM | C SHA-384 and SHA-512 |
| P-256 field and order operations, P-384 field operations | BMI2 | Corresponding C implementation |
| P-256 point multiplication and verification, inverse modulo the order | BMI2 and ADX; AVX2 with OS support for XMM/YMM for table scans, otherwise SSE2 | P-256 field and order operations with BMI2, then C |
| SHA-256 Hash_DRBG | SHA instructions, SSSE3 and SSE2 | C Hash_DRBG |

AVX2 selection checks AVX, OSXSAVE and enabled XMM/YMM state before using
vector instructions. SHA-256 uses XMM instructions without AVX state.
Its C fallback honors `SHARKSSL_SHA256_SMALL_FOOTPRINT`.
With SHA-256 assembly, the SHA-256 Hash_DRBG computes two blocks at a
time for generation and derivation. Its output is identical to the C path.
Each endpoint selects its local implementation independently of TLS cipher
negotiation. Keep AES contexts on processors with the same capabilities as
the processor that constructed them; do not serialize internal contexts.

The AES block API, CBC, CTR and CCM use `SharkSslAesCtx`. These application
APIs do not add TLS cipher suites. SharkSSL TLS uses AES-GCM or
ChaCha20-Poly1305 for record protection.

Processor-specific assembly does not by itself establish constant-time
behavior for every caller or resistance to physical side channels. Keep
the normal SharkSSL timing protections enabled and use the public APIs.
