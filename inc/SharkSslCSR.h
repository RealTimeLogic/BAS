/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslCSR.h 7286 2026-12-31 04:13:51Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef _SharkSslCSR_h
#define _SharkSslCSR_h

/**
 * \file SharkSslCSR.h
 * \brief Certificate path verification and issuer policy for CSR signing
 */

#include "SharkSSL.h"

#ifdef __cplusplus
extern "C" {
#endif

#if (SHARKSSL_ENABLE_CSR_SIGNING || SHARKSSL_ENABLE_SIGNER_CHAIN)
/** A borrowed DER certificate and its actual byte length. */
typedef struct SharkSslCertDER
{
   const U8 *data;
   U16 length;
} SharkSslCertDER;
#endif

#if SHARKSSL_ENABLE_SIGNER_CHAIN
#define SHARKSSL_SIGNER_CHAIN_MAX_DEPTH          8
#define SHARKSSL_SIGNER_CHAIN_MAX_INTERMEDIATES  32

/**
 * Build a certificate path from signer to a self-issued CA in trustedRoots.
 * You can supply untrusted intermediate certificates in any order. Only
 * roots from your local keyring can end the path.
 * Supply utcNow as a NUL-terminated UTC string in YYYYMMDDHHMMSS format.
 * Set codeSigning to 1 to require the codeSigning EKU on the signer. If the
 * signer has a Key Usage extension, it must allow digitalSignature. Each CA
 * with an EKU must allow codeSigning. Set codeSigning to 0 to check the
 * path without an application-purpose check.
 *
 * Returns the number of certificates on success. path receives borrowed DER
 * views in signer-to-root order, including the selected local root. Keep the
 * input DER alive while using the result. A negative return leaves path
 * untouched. pathCapacity counts entries. Use a separate output array.
 *
 * This offline profile requires an end-entity signer. It accepts X.509 v3
 * certificates up to 32767 bytes, exact DER name matches and enabled SHA-2
 * certificate signatures. It checks validity, CA constraints, key usage and
 * authority key identifiers. Certificates requiring name-constraint or
 * certificate-policy processing are rejected. Supply at most 32
 * intermediates. Paths contain up to eight certificates and the
 * search permits 128 signature checks. Revocation and CMS signature checks
 * belong to the caller.
 */
SHARKSSL_API int SharkSslCert_verifySignerChain(const SharkSslCertDER *signer, const SharkSslCertDER *intermediates, const SharkSslCertDER *trustedRoots, const char *utcNow, SharkSslCertDER *path, U16 intermediateCount, U16 rootCount, U16 pathCapacity, U8 codeSigning);
#endif

#if (SHARKSSL_ENABLE_CSR_SIGNING)
/**
 * Issuer-selected certificate profiles. CSR extensions are validated but
 * never copied to the certificate. CA profiles require an explicit
 * pathLenConstraint. Use 0xFFFF for leaves.
 */
#define SHARKSSL_CERT_PROFILE_ROOT_CA                 1
#define SHARKSSL_CERT_PROFILE_INTERMEDIATE_CA         2
#define SHARKSSL_CERT_PROFILE_TLS_SERVER              3
#define SHARKSSL_CERT_PROFILE_TLS_CLIENT              4
#define SHARKSSL_CERT_PROFILE_OPCUA_SERVER            5
#define SHARKSSL_CERT_PROFILE_OPCUA_CLIENT            6
/** Compatibility spelling of TLS_SERVER with SHARKSSL_CERT_SELF_SIGNED. */
#define SHARKSSL_CERT_PROFILE_TLS_SERVER_SELF_SIGNED  7

/** OR with one TLS or OPC UA profile to require self-signing with the
    subject key. Do not supply an issuer certificate or use with CA profiles. */
#define SHARKSSL_CERT_SELF_SIGNED                     0x80

#define SHARKSSL_CERT_SAN_DNS                         2
#define SHARKSSL_CERT_SAN_URI                         6
#define SHARKSSL_CERT_SAN_IP                          7

/** Use ASCII bytes for DNS names and URIs. Encode IP addresses as 4 or 16
    bytes in network order. */
typedef struct SharkSslCertSAN
{
   const U8 *value;
   U16 length;
   U8 type;
} SharkSslCertSAN;

typedef struct SharkSslCertProfile
{
   int (*approveSANs)(void *context, const SharkSslCertSAN *names, U16 count);
   void *context;
   U16 pathLenConstraint;
   U8 type; /**< One SHARKSSL_CERT_PROFILE_* value plus any permitted modifier. */
} SharkSslCertProfile;

/**
 * Validate an imported CA chain before enabling its issuing key. chain[0]
 * is the operational CA and chain[count - 1] must be byte-for-byte equal to
 * trustedRoot. expectedKey is the operational CA's SharkSSL public key.
 * utcNow is a NUL-terminated YYYYMMDDHHMMSS UTC timestamp. Rejects weak
 * signatures, unsupported constraints, and chains over eight certificates
 * or with DER entries over 32767 bytes. Issuer/subject names must have the
 * same DER encoding; self-issued CAs count toward path length. Returns zero
 * only when all checks pass. The caller selects the trusted root from its
 * configured trust store and revalidates when the time or chain changes.
 */
SHARKSSL_API int
SharkSslCert_validateCAChain(const SharkSslCertDER *chain,
                            const SharkSslCertDER *trustedRoot,
                            const SharkSslKey expectedKey,
                            const char *utcNow,
                            U16 count);

/**
 * Check an issued leaf against the approved key, exact typed DNS/URI/IP SAN
 * set, issuer, and validity timestamps. The issuer certificate must already
 * belong to a validated CA chain. The function verifies the leaf signature
 * with that issuer's public key and rejects cA=TRUE or keyCertSign. Profile
 * purposes and revocation remain the caller's policy checks. DER inputs are
 * bounded to 32767 bytes and the SAN set to 16 entries. Timestamps are
 * NUL-terminated YYYYMMDDHHMMSS UTC strings. Returns zero only on success.
 */
SHARKSSL_API int
SharkSslCert_validateIssuedIdentity(const SharkSslCertDER *issued,
                                    const SharkSslCertDER *issuer,
                                    const SharkSslKey expectedKey,
                                    const SharkSslCertSAN *approvedSANs,
                                    const char *validFrom,
                                    const char *validTo,
                                    const char *utcNow,
                                    U16 sanCount);

/**
 * Sign a verified CSR under an explicit issuer policy. For a TLS or OPC UA
 * leaf, approveSANs may be NULL when SHARKSSL_CERT_SELF_SIGNED is set.
 * In that case the signer accepts the validated names chosen by the caller.
 * Otherwise the callback is required and must return zero only when all
 * names match the authorized enrollment identity. The callback receives pointers
 * into csrData that remain valid only during this call. No requested
 * extension bytes are copied to the certificate. Root CA requires caCert
 * to be NULL and privKey to match the CSR. Intermediate CA requires caCert.
 * For a self-signed TLS or OPC UA leaf, OR SHARKSSL_CERT_SELF_SIGNED
 * into type, pass NULL for caCert and sign with the CSR's own key.
 * Without the modifier, TLS requires an issuer. For compatibility, OPC UA
 * also permits self-signing when caCert is NULL and the modifier is absent.
 * Self-signed TLS servers require a DNS/IP SAN. TLS leaves have cA=FALSE,
 * serverAuth or clientAuth respectively, and no CA signing usage.
 * Self-signed OPC UA leaves have cA=FALSE and include keyCertSign.
 * When supplied, caCert must identify a CA permitted to sign and its
 * attached signing key must match the certificate's public key. The caller
 * must validate the issuer's trust chain and current validity separately.
 * For an Ed25519 or Ed448 issuer use SHARKSSL_HASHID_NONE, independently
 * of the signature on the request. Native privKey is a key-only vector.
 * OPC UA profiles require exactly one absolute URI SAN, nonempty commonName
 * and organization, and a DNS/IP SAN for servers. They select OPC UA Key
 * Usage for the subject's RSA/ECC key; servers include both TLS EKU purposes.
 * validFrom and validTo use UTC YYYYMMDDHHMMSS. On success, signedCSR
 * receives an allocated SharkSSL certificate that the caller frees with
 * baFree; the return value is its size. Require both a positive size and a
 * non-NULL output. Failure leaves the output NULL and returns a negative value.
 */
SHARKSSL_API int
SharkSslCert_signCSR(SharkSslCert *signedCSR,
                    const SharkSslCertProfile *profile,
                    const U8 *csrData,
                    const SharkSslCert caCert,
                    const SharkSslKey privKey,
                    const char *validFrom,
                    const char *validTo,
                    int csrDataLen,
                    SharkCertSerialNumber serialNumber,
                    U8 hashID);
#if SHARKSSL_PSA_CONSUMER
/**
 * Sign a verified CSR with a PSA RSA or P-256/P-384/P-521 ECDSA private handle
 * The public key of the handle must match caCert or the self-signed CSR
 * The returned SharkSSL certificate contains no private key
 */
SHARKSSL_API int SharkSslCert_signCSRWithPSAKey(SharkSslCert *signedCSR,
                                               const SharkSslCertProfile *profile,
                                               const U8 *csrData,
                                               const SharkSslCert caCert,
                                               const char *validFrom,
                                               const char *validTo,
                                               int csrDataLen,
                                               SharkCertSerialNumber serialNumber,
                                               psa_key_id_t psaSignKey,
                                               U8 hashID);
#if SHARKSSL_ENABLE_EDDSA
/**
 * Sign a verified CSR with a PSA Ed25519 or Ed448 PureEdDSA private handle
 * The public key of the handle must match caCert or the self-signed CSR
 * The returned SharkSSL certificate contains no private key
 */
SHARKSSL_API int
SharkSslCert_signCSRWithPSAEdDSAKey(SharkSslCert *signedCSR,
                                    const SharkSslCertProfile *profile,
                                    const U8 *csrData,
                                    const SharkSslCert caCert,
                                    const char *validFrom,
                                    const char *validTo,
                                    int csrDataLen,
                                    SharkCertSerialNumber serialNumber,
                                    psa_key_id_t psaSignKey);
#endif
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif
