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
 *   $Id: SharkSslASN1.h 7195 2026-12-15 01:44:42Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2018 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied. Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef _SharkSslASN1_h
#define _SharkSslASN1_h

/**
 * \file SharkSslASN1.h
 * \brief ASN.1 macros
 */


#include "SharkSslEx.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * ASN.1 tags for DER encoding. See the [ASN.1
 * introduction](http://luca.ntop.org/Teaching/Appunti/asn1.html), the
 * [X.509 guide](https://www.cs.auckland.ac.nz/~pgut001/pubs/x509guide.txt)
 * and [ITU-T
 * X.690](http://www.itu.int/ITU-T/studygroups/com10/languages/X.690_1297.pdf).
 */
#define SHARKSSL_ASN1_BOOLEAN                         0x01
#define SHARKSSL_ASN1_INTEGER                         0x02
#define SHARKSSL_ASN1_BIT_STRING                      0x03
#define SHARKSSL_ASN1_OCTET_STRING                    0x04
#define SHARKSSL_ASN1_NULL                            0x05
#define SHARKSSL_ASN1_OID                             0x06
#define SHARKSSL_ASN1_UTF8_STRING                     0x0C
#define SHARKSSL_ASN1_SEQUENCE                        0x10
#define SHARKSSL_ASN1_SET                             0x11
#define SHARKSSL_ASN1_PRINTABLE_STRING                0x13
#define SHARKSSL_ASN1_T61_STRING                      0x14
#define SHARKSSL_ASN1_IA5_STRING                      0x16
#define SHARKSSL_ASN1_UTC_TIME                        0x17
#define SHARKSSL_ASN1_GENERALIZED_TIME                0x18
#define SHARKSSL_ASN1_BMP_STRING                      0x1E
#define SHARKSSL_ASN1_CONSTRUCTED                     0x20
#define SHARKSSL_ASN1_CONTEXT_SPECIFIC                0x80
#define SHARKSSL_ASN1_ALGO_ID_ED25519                 0x90
#define SHARKSSL_ASN1_ALGO_ID_ED448                   0xA0
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65                 0xB0
#define SHARKSSL_ASN1_ALGO_ID_MLDSA44                 0xC0
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87                 0xD0
/* Composite signatures use the full ID to distinguish profiles sharing a pre-hash. */
#define SHARKSSL_ASN1_ALGO_ID_MLDSA44_RSA2048_PSS     0xE8
#define SHARKSSL_ASN1_ALGO_ID_MLDSA44_RSA2048_PKCS15  0xE9
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_RSA3072_PSS     0xEA
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_RSA3072_PKCS15  0xEB
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_RSA4096_PSS     0xEC
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_RSA4096_PKCS15  0xED
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_RSA3072_PSS     0xEE
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_RSA4096_PSS     0xEF
#define SHARKSSL_ASN1_ALGO_ID_MLDSA44_P256            0xF4
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_P256            0xF6
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_P384            0xF7
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_P384            0xF8
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_BP256           0xF9
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_BP384           0xFA
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_P521            0xFB
#define SHARKSSL_ASN1_ALGO_ID_MLDSA44_ED25519         0xFC
#define SHARKSSL_ASN1_ALGO_ID_MLDSA65_ED25519         0xFD
#define SHARKSSL_ASN1_ALGO_ID_MLDSA87_ED448           0xFE
#define SHARKSSL_ASN1_IS_MLDSA_COMPOSITE(id)          ((id) >= SHARKSSL_ASN1_ALGO_ID_MLDSA44_RSA2048_PSS)
#define SHARKSSL_ASN1_MIN_INTEGER_TLV_LEN             3

/**
 * {joint-iso-itu-t(2) ds(5) attributeType(4)
 */
#define SHARKSSL_OID_JIIT_DS                          0x55
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE                 0x04
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_CN              0x03
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_SERIAL          0x05
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_COUNTRY         0x06
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_LOCALITY        0x07
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_PROVINCE        0x08
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_ORGANIZATION    0x0A
#define SHARKSSL_OID_JIIT_DS_ATTRTYPE_UNIT            0x0B
/**
 * {joint-iso-itu-t(2) ds(5) certificateExtension(29)
 */
#define SHARKSSL_OID_JIIT_DS_CERTEXT                  0x1D
#define SHARKSSL_OID_JIIT_DS_CERTEXT_SUBJECTKEYID     0x0E
#define SHARKSSL_OID_JIIT_DS_CERTEXT_KEYUSAGE         0x0F
#define SHARKSSL_OID_JIIT_DS_CERTEXT_SUBJALTNAMES     0x11
#define SHARKSSL_OID_JIIT_DS_CERTEXT_BASICCONSTRAINTS 0x13
#define SHARKSSL_OID_JIIT_DS_CERTEXT_NAMECONSTRAINTS  0x1E
#define SHARKSSL_OID_JIIT_DS_CERTEXT_CERTPOLICIES     0x20
#define SHARKSSL_OID_JIIT_DS_CERTEXT_AUTHORITYKEYID   0x23
#define SHARKSSL_OID_JIIT_DS_CERTEXT_EXTKEYUSAGE      0x25

/* Final arcs of the X.509 id-kp key purpose OIDs (1.3.6.1.5.5.7.3). */
#define SHARKSSL_OID_KP_SERVERAUTH                    0x01
#define SHARKSSL_OID_KP_CLIENTAUTH                    0x02
#define SHARKSSL_OID_KP_CODESIGNING                   0x03
#define SHARKSSL_OID_KP_EMAILPROTECTION               0x04
#define SHARKSSL_OID_KP_TIMESTAMPING                  0x08
#define SHARKSSL_OID_KP_OCSPSIGNING                   0x09

/* Implicit field tags in the X.509 AuthorityKeyIdentifier extension. */
#define SHARKSSL_ASN1_AKI_KEY_ID                      SHARKSSL_ASN1_CONTEXT_SPECIFIC
#define SHARKSSL_ASN1_AKI_CERT_ISSUER                 (SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | 1)
#define SHARKSSL_ASN1_AKI_CERT_SERIAL                 (SHARKSSL_ASN1_CONTEXT_SPECIFIC | 2)

/** 
 * PKCS #10: Certificate Request tags
 * https://tools.ietf.org/html/rfc2986
 *
 */
#define SHARKSSL_CSR_TAG_ATTRIBUTES                   0x00

/**
 * RSASSA-PSS-params context-specific fields (RFC 4055)
 */
#define SHARKSSL_ASN1_PSS_TAG_HASH_ALGORITHM          0x00
#define SHARKSSL_ASN1_PSS_TAG_MASK_GEN_ALGORITHM      0x01
#define SHARKSSL_ASN1_PSS_TAG_SALT_LENGTH             0x02

/**
 * X.509v3 tags
 * https://www.cs.auckland.ac.nz/~pgut001/pubs/x509guide.txt
 * https://www.ietf.org/rfc/rfc2459.txt
 */
#define SHARKSSL_X509_TAG_VERSION                     0x00
#define SHARKSSL_X509_TAG_ISSUERUNIQUEID              0x01
#define SHARKSSL_X509_TAG_SUBJECTUNIQUEID             0x02
#define SHARKSSL_X509_TAG_EXTENSIONS                  0x03

/**
 * ECC private key tags
 * https://www.ietf.org/rfc/rfc5915.txt
 */
#define SHARKSSL_ECC_PRIVKEY_TAG_PARAMETERS           0x00
#define SHARKSSL_ECC_PRIVKEY_TAG_PUBLIC_KEY           0x01

/**
 * X.509 v3 Key Usage Extension flags
 */
#define SHARKSSL_X509_KU_DIGITAL_SIGNATURE            0x80
#define SHARKSSL_X509_KU_NON_REPUDIATION              0x40
#define SHARKSSL_X509_KU_KEY_ENCIPHERMENT             0x20
#define SHARKSSL_X509_KU_DATA_ENCIPHERMENT            0x10
#define SHARKSSL_X509_KU_KEY_AGREEMENT                0x08
#define SHARKSSL_X509_KU_KEY_CERT_SIGN                0x04
#define SHARKSSL_X509_KU_CRL_SIGN                     0x02

/**
 * Netscape certificate type bit masks for SharkSslBitExtReq.
 * Combine the required SSL client, SSL server, object-signing, SSL CA or
 * object-signing CA masks with bitwise OR. These describe the Netscape
 * certificate-type extension, separately from X.509 Key Usage.
 */
#define SHARKSSL_X509_NS_CERT_TYPE_SSL_CLIENT         0x80
#define SHARKSSL_X509_NS_CERT_TYPE_SSL_SERVER         0x40
#define SHARKSSL_X509_NS_CERT_TYPE_OBJECT_SIGNING     0x10
#define SHARKSSL_X509_NS_CERT_TYPE_SSL_CA             0x04
#define SHARKSSL_X509_NS_CERT_TYPE_OBJECT_SIGNING_CA  0x01


typedef struct SubjectAltNameEnumerator SharkSslParseASN1;
typedef SharkSslParseASN1 SharkSslASN1;


/* OID's - length has to match the content in SharkSslASN1.c */
extern const U8 sharkssl_oid_CN[3];
extern const U8 sharkssl_oid_serial[3];
extern const U8 sharkssl_oid_country[3];
extern const U8 sharkssl_oid_locality[3];
extern const U8 sharkssl_oid_province[3];
extern const U8 sharkssl_oid_organization[3];
extern const U8 sharkssl_oid_unit[3];
extern const U8 sharkssl_oid_emailAddress[9];
extern const U8 sharkssl_oid_csr_ext_req[9];
extern const U8 sharkssl_oid_signedData[9];
extern const U8 sharkssl_oid_ns_cert_type[9];
extern const U8 sharkssl_oid_key_usage[3];
extern const U8 sharkssl_oid_san[3];
extern const U8 sharkssl_oid_basic_constraints[3];
extern const U8 sharkssl_oid_ecPublicKey[7];
extern const U8 sharkssl_oid_prime192v1[8];
extern const U8 sharkssl_oid_prime256v1[8];
extern const U8 sharkssl_oid_ecdsaWithSHA1[7];
extern const U8 sharkssl_oid_ecdsaWithSHA256[8];
extern const U8 sharkssl_oid_ecdsaWithSHA384[8];
extern const U8 sharkssl_oid_ecdsaWithSHA512[8];
extern const U8 sharkssl_oid_secp224r1[5];
extern const U8 sharkssl_oid_secp384r1[5];
extern const U8 sharkssl_oid_secp521r1[5];
extern const U8 sharkssl_oid_brainpoolP256r1[9];
extern const U8 sharkssl_oid_brainpoolP384r1[9];
extern const U8 sharkssl_oid_brainpoolP512r1[9];
extern const U8 sharkssl_oid_curve25519[9];
extern const U8 sharkssl_oid_rsaEncryption[9];          
extern const U8 sharkssl_oid_md2withRSAEncryption[9];
extern const U8 sharkssl_oid_md5withRSAEncryption[9];
extern const U8 sharkssl_oid_sha1withRSAEncryption[9];  
extern const U8 sharkssl_oid_sha256withRSAEncryption[9];
extern const U8 sharkssl_oid_sha384withRSAEncryption[9];
extern const U8 sharkssl_oid_sha512withRSAEncryption[9];
extern const U8 sharkssl_oid_md5[8];
extern const U8 sharkssl_oid_sha1[5];
extern const U8 sharkssl_oid_sha256[9];
extern const U8 sharkssl_oid_sha384[9];
extern const U8 sharkssl_oid_sha512[9];
extern const U8 sharkssl_oid_pkcs5PBES2[9];
extern const U8 sharkssl_oid_pkcs5PBKDF2[9];
extern const U8 sharkssl_oid_HMACWithSHA256[8];
#if (SHARKSSL_ENABLE_AES_CBC || SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE)
extern const U8 sharkssl_oid_aes128cbc[9];
extern const U8 sharkssl_oid_aes256cbc[9];
#endif
#if (SHARKSSL_ENABLE_RSA && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_rsassaPss[9];
extern const U8 sharkssl_oid_mgf1[9];
#endif
#if SHARKSSL_ENABLE_EDDSA
extern const U8 sharkssl_oid_ed25519[3];
extern const U8 sharkssl_oid_ed448[3];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA2048_CERT && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_mldsa44Rsa2048PssSha256[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA2048_CERT && SHARKSSL_ENABLE_RSA_PKCS1)
extern const U8 sharkssl_oid_mldsa44Rsa2048Pkcs15Sha256[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA3072_CERT && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_mldsa65Rsa3072PssSha512[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA3072_CERT && SHARKSSL_ENABLE_RSA_PKCS1)
extern const U8 sharkssl_oid_mldsa65Rsa3072Pkcs15Sha512[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA4096_CERT && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_mldsa65Rsa4096PssSha512[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA4096_CERT && SHARKSSL_ENABLE_RSA_PKCS1)
extern const U8 sharkssl_oid_mldsa65Rsa4096Pkcs15Sha512[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA3072_CERT && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_mldsa87Rsa3072PssSha512[8];
#endif
#if (SHARKSSL_HAS_MLDSA_RSA4096_CERT && SHARKSSL_ENABLE_RSASSA_PSS)
extern const U8 sharkssl_oid_mldsa87Rsa4096PssSha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_P256_CERT
extern const U8 sharkssl_oid_mldsa44EcdsaP256Sha256[8];
#if SHARKSSL_USE_SHA_512
extern const U8 sharkssl_oid_mldsa65EcdsaP256Sha512[8];
#endif
#endif
#if SHARKSSL_HAS_MLDSA_P384_CERT
extern const U8 sharkssl_oid_mldsa65EcdsaP384Sha512[8];
extern const U8 sharkssl_oid_mldsa87EcdsaP384Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_BP256_CERT
extern const U8 sharkssl_oid_mldsa65EcdsaBp256Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_BP384_CERT
extern const U8 sharkssl_oid_mldsa87EcdsaBp384Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_P521_CERT
extern const U8 sharkssl_oid_mldsa87EcdsaP521Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_ED25519_CERT
extern const U8 sharkssl_oid_mldsa44Ed25519Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_ED25519_CERT
extern const U8 sharkssl_oid_mldsa65Ed25519Sha512[8];
#endif
#if SHARKSSL_HAS_MLDSA_ED448_CERT
extern const U8 sharkssl_oid_mldsa87Ed448Shake256[8];
#endif


#define sharkssl_oid_ex(type)  (const U8*)sharkssl_oid_ ## type, (sizeof(sharkssl_oid_ ## type)/sizeof(sharkssl_oid_ ## type[0]))



/* never call these functions directly but only through the macros below */
int SharkSslParseASN1_getLength(SharkSslParseASN1 *o);
SHARKSSL_API int SharkSslParseASN1_getType(SharkSslParseASN1 *o, U8 ASN1type);  /* dataptr, datalen are valid */
SHARKSSL_API int SharkSslParseASN1_getSetSeq(SharkSslParseASN1 *o, U8 ASN1id);

#define SharkSslParseASN1_getBool(o)            SharkSslParseASN1_getType(o, SHARKSSL_ASN1_BOOLEAN)
#define SharkSslParseASN1_getInt(o)             SharkSslParseASN1_getType(o, SHARKSSL_ASN1_INTEGER)
#define SharkSslParseASN1_getBitString(o)       SharkSslParseASN1_getType(o, SHARKSSL_ASN1_BIT_STRING)
#define SharkSslParseASN1_getOctetString(o)     SharkSslParseASN1_getType(o, SHARKSSL_ASN1_OCTET_STRING)
#define SharkSslParseASN1_getNULL(o)            SharkSslParseASN1_getType(o, SHARKSSL_ASN1_NULL)
#define SharkSslParseASN1_getOID(o)             SharkSslParseASN1_getType(o, SHARKSSL_ASN1_OID)
#define SharkSslParseASN1_getUTCTime(o)         SharkSslParseASN1_getType(o, SHARKSSL_ASN1_UTC_TIME) 
#define SharkSslParseASN1_getGenTime(o)         SharkSslParseASN1_getType(o, SHARKSSL_ASN1_GENERALIZED_TIME)
#define SharkSslParseASN1_getIssuerUniqueID(o)  SharkSslParseASN1_getType(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_ISSUERUNIQUEID)
#define SharkSslParseASN1_getSubjectUniqueID(o) SharkSslParseASN1_getType(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_SUBJECTUNIQUEID)
#define SharkSslParseASN1_getExtensions(o)      SharkSslParseASN1_getType(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_EXTENSIONS)
#define SharkSslParseASN1_getCSRAttributes(o)   SharkSslParseASN1_getType(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_CSR_TAG_ATTRIBUTES)

#define SharkSslParseASN1_getECParameters(o)    SharkSslParseASN1_getSetSeq(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ECC_PRIVKEY_TAG_PARAMETERS)
#define SharkSslParseASN1_getECPublicKey(o)     SharkSslParseASN1_getSetSeq(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ECC_PRIVKEY_TAG_PUBLIC_KEY)
#define SharkSslParseASN1_getVersion(o)         SharkSslParseASN1_getSetSeq(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_VERSION)
#define SharkSslParseASN1_getSet(o)             SharkSslParseASN1_getSetSeq(o, SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ASN1_SET)
#define SharkSslParseASN1_getSequence(o)        SharkSslParseASN1_getSetSeq(o, SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ASN1_SEQUENCE)

int SharkSslParseASN1_getContextSpecific(SharkSslParseASN1 *o, U8 *tag);
int SharkSslParseASN1_parseCertSignatureAlgorithm(SharkSslParseASN1 *o);


/** 
Opaque object used when creating
[ASN.1](https://en.wikipedia.org/wiki/Abstract_Syntax_Notation_One)
encoded data.
*/
typedef struct SharkSslASN1Create
{
   U8 *start;
   U8 *end;
   U8 *ptr;
} SharkSslASN1Create;

/**
 * Requested one-byte extension bit mask for CSR creation.
 * Use SHARKSSL_X509_KU_* masks for Key Usage or
 * SHARKSSL_X509_NS_CERT_TYPE_* masks for Netscape certificate type.
 * This is not an Extended Key Usage OID list.
 */
typedef struct SharkSslBitExtReq
{
   U8 bits;
} SharkSslBitExtReq;


#define SharkSslASN1Create_getLen(o) ((int)((o)->end - (o)->ptr))
#define SharkSslASN1Create_getData(o) ((o)->ptr)

/** 
  Returns the length of the ASN.1 encoded data.
  \param o ASN.1 instance
  \param startOfDataPtr pointer to the beginning of the ASN.1 encoded data
*/
#define SharkSslASN1Create_getDataLen(o, startOfDataPtr) (*(startOfDataPtr) = (o)->ptr, (int)((o)->end - (o)->ptr))

SHARKSSL_API void SharkSslASN1Create_constructor(SharkSslASN1Create *o, U8 *buf, int bufSize);
SHARKSSL_API int  SharkSslASN1Create_int(SharkSslASN1Create *o, const U8 *intptr, int len);

SHARKSSL_API int  SharkSslASN1Create_length(SharkSslASN1Create *o, int len);
SHARKSSL_API int  SharkSslASN1Create_tag(SharkSslASN1Create *o, U8 ASN1type);

#define SharkSslASN1Create_bitString(o)        SharkSslASN1Create_tag(o, SHARKSSL_ASN1_BIT_STRING)
#define SharkSslASN1Create_octetString(o)      SharkSslASN1Create_tag(o, SHARKSSL_ASN1_OCTET_STRING)
#define SharkSslASN1Create_printableString(o)  SharkSslASN1Create_tag(o, SHARKSSL_ASN1_PRINTABLE_STRING)
#define SharkSslASN1Create_IA5String(o)        SharkSslASN1Create_tag(o, SHARKSSL_ASN1_IA5_STRING)
#define SharkSslASN1Create_extensions(o)       SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_EXTENSIONS)
#define SharkSslASN1Create_version(o)          SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_X509_TAG_VERSION)
#define SharkSslASN1Create_CSRAttributes(o)    SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_CSR_TAG_ATTRIBUTES)
#define SharkSslASN1Create_ECParameters(o)     SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ECC_PRIVKEY_TAG_PARAMETERS)
#define SharkSslASN1Create_ECPublicKey(o)      SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONTEXT_SPECIFIC | SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ECC_PRIVKEY_TAG_PUBLIC_KEY)

#define SharkSslASN1Create_set(o)              SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ASN1_SET)
#define SharkSslASN1Create_sequence(o)         SharkSslASN1Create_tag(o, SHARKSSL_ASN1_CONSTRUCTED | SHARKSSL_ASN1_SEQUENCE)

#if (SHARKSSL_ENABLE_CSR_CREATION || SHARKSSL_ENABLE_CSR_SIGNING || SHARKSSL_ENABLE_ASN1_KEY_CREATION)
SHARKSSL_API int SharkSslASN1Create_oid(SharkSslASN1Create *o, const U8 *oid, int oidLen);
SHARKSSL_API int SharkSslASN1Create_raw(SharkSslASN1Create *o, const void *data, int size);
#endif
#if (SHARKSSL_ENABLE_CSR_CREATION || SHARKSSL_ENABLE_CSR_SIGNING)
SHARKSSL_API int SharkSslASN1Create_email(SharkSslASN1Create *o, const U8 *oid, int oidLen, const U8 *email, int emailLen);
SHARKSSL_API int SharkSslASN1Create_name(SharkSslASN1Create *o, const U8 *oid, int oidLen, const U8 *name, int nameLen);
#endif
#if (SHARKSSL_ENABLE_CSR_SIGNING)
SHARKSSL_API int  SharkSslASN1Create_boolean(SharkSslASN1Create *o, U8 boolean);
#endif


/* Semi public (non documented) types and functions */
SHARKSSL_API int sharkssl_PEM_getSeqVersion(SharkSslParseASN1 *parseKey, U32 len);
SHARKSSL_API U8 SharkSslParseASN1_getAlgoID(const SharkSslParseASN1 *o);
SHARKSSL_API U8 SharkSslParseASN1_getCurveID(const SharkSslParseASN1 *o);

/**
 * heterogeneous usage of _getAlgoID to detect ecPublicKey OID in EC
 * public certs
 */
#define ALGO_OID_EC_PUBLIC_KEY             SHARKSSL_OID_EC_PUBLIC_KEY

#define SHARKSSL_EC_CURVE_ID_UNKNOWN    0
#define SHARKSSL_EC_POINT_UNCOMPRESSED  0x04


#ifdef __cplusplus
}
#endif

#endif
