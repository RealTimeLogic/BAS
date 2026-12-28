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
 *   $Id: SharkSslEx.h 7255 2026-12-22 19:11:01Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2013 - 2026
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
#ifndef _SharkSslEx_h
#define _SharkSslEx_h

#include "SharkSSL.h"

/* Macro set for the host-integrated build */
#ifndef ThreadLib_hpp
#ifndef BaTime
#include <time.h>
typedef time_t BaTime;
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** SubjectAltName Iterator */
typedef struct SubjectAltNameEnumerator
{
   U8 *ptr, *dataptr; 
   U32 len,  datalen;
}
SubjectAltNameEnumerator;  

/**
 * SubjectAltName
 */
typedef struct SubjectAltName
{
   U8  *ptr;
   SharkSslSANLen len;
   U8  tag;
} SubjectAltName;

#define SubjectAltName_getTag(o)   ((o)->tag)
#define SubjectAltName_getLen(o)   ((o)->len)
#define SubjectAltName_getPtr(o)   ((o)->ptr)
#define SubjectAltName_isValid(o)  (NULL != SubjectAltName_getPtr(o))

SHARKSSL_API void SubjectAltNameEnumerator_constructor(SubjectAltNameEnumerator *o, U8 *ptr, SharkSslSANLen len);
SHARKSSL_API void SubjectAltNameEnumerator_getElement(SubjectAltNameEnumerator *o, SubjectAltName *s);
#define SubjectAltNameEnumerator_nextElement SubjectAltNameEnumerator_getElement

/**
 * possible values for SubjectAltName_getTag
 * see https://tools.ietf.org/html/rfc5280#section-4.2.1.6
 */
#define SUBJECTALTNAME_OTHERNAME         0
#define SUBJECTALTNAME_RFC822NAME        1
#define SUBJECTALTNAME_DNSNAME           2
#define SUBJECTALTNAME_X400ADDRESS       3
#define SUBJECTALTNAME_DIRECTORYNAME     4
#define SUBJECTALTNAME_EDIPARTYNAME      5
#define SUBJECTALTNAME_URI               6
#define SUBJECTALTNAME_IPADDRESS         7


/**
 * Case insensitive string compare.
 */
SHARKSSL_API int sharkStrCaseCmp(
   const char *a, int aLen, const char *b, int bLen);


/**
 * Compare a length-delimited ASCII reference name with the certificate.
 * A canonical dotted-decimal IPv4 address or an unbracketed IPv6 address
 * must match an iPAddress SAN. The function rejects ambiguous IPv4 spellings,
 * non-ASCII names and embedded NULs. Convert internationalized names to
 * ASCII A-labels before you call it.
 */
SHARKSSL_API int sharkSubjectSubjectAltCmp(
   const char *cn, U16 cnLen, U8 *subjAltPtr, SharkSslSANLen subjAltLen, const char *name, U16 nameLen);

/**
 * Converts the expected certificate time string format
 * YY[YY]MMDDHHMMSSZ
 * to seconds since Jan 1, 1970.
 */
SHARKSSL_API BaTime sharkParseCertTime(const U8 *utc, U8 len);



/**
 * @addtogroup SharkSslInfoAndCodes
 * @{
 */

/** #SharkSslCon_trusted return values */ 
typedef enum
{
   /**
    * The handshake has not completed or SharkSSL invalidated the
    * connection.
    */
   SharkSslConTrust_NotSSL=10,

   /**
    * SharkSSL could establish neither chain trust nor a name match.
    */
   SharkSslConTrust_None,

   /**
    * SharkSSL trusts the certificate chain, but the certificate does not
    * match the expected name.
    */
   SharkSslConTrust_Cert,

   /**
    * The certificate matches the expected name, but SharkSSL does not trust
    * the chain.
    */
   SharkSslConTrust_Cn,

   /**
    * SharkSSL trusts the chain. If you supplied a name, it matched. With
    * SHARKSSL_CHECK_DATE=1, this result means the date checks failed or a
    * NULL name skipped those checks.
    */
   SharkSslConTrust_CertCn,

   /**
    * With SHARKSSL_CHECK_DATE=1, the chain, expected name and dates passed
    * verification. SharkSSL uses #baGetUnixTime to check the leaf and
    * intermediate certificates. It skips the root trust anchor. With date
    * checks off, this name aliases SharkSslConTrust_CertCn.
    */
   SharkSslConTrust_CertCnDate
} SharkSslConTrust;

#if SHARKSSL_CHECK_DATE == 0
#define SharkSslConTrust_CertCnDate SharkSslConTrust_CertCn
#endif


/** @} */ /* end group SharkSslInfoAndCodes */ 

#if (SHARKSSL_SSL_SERVER_CODE || SHARKSSL_SSL_CLIENT_CODE)
/**
 * @addtogroup SharkSslApi
 * @{
 */

/**
 * Return the peer's trust status and certificate. \anchor api_SharkSslCon_trusted
 * This function extends #SharkSslCon_trustedCA with reference-name and optional certificate-date
 * checks. It returns #SharkSslConTrust_NotSSL with a NULL certificate output
 * until the current handshake completes and after connection invalidation.
 * Use a DNS name, a canonical dotted-decimal IPv4 address or an unbracketed
 * IPv6 address. An IP address must match an iPAddress SAN.
 *
 * \param o the SharkSslCon object.
 * \param name the NUL-terminated ASCII reference name used for the connection.
 * Reject embedded NULs before converting length-delimited input to this C
 * string. Supply the same canonical identity to the resolver and this
 * function; SharkSSL does not inspect the connected socket address. Remove
 * URL brackets before passing an IPv6 address. A NULL name skips identity
 * matching and certificate date checks. Always supply the expected name
 * when you authenticate a named endpoint.
 * \param cPtr optional output for the connection's SharkSslCertInfo object.
 * \returns SharkSslConTrust.
 * \sa SharkSslConTrust and SharkSslCon_trustedCA.
 */
SHARKSSL_API SharkSslConTrust SharkSslCon_trusted(
   SharkSslCon *o, const char *name, SharkSslCertInfo **cPtr);

/** @} */ /* end group SharkSslApi */ 
#endif

#ifdef __cplusplus
}
#endif

#endif
