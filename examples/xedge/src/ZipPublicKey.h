/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Application Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: ZipPublicKey.h 7280 2026-12-30 21:45:56Z wini $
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

/* When macro USE_ZIPSIGNATURE is defined.

   Enable signed ZIP file enforcement. Create 'zipPubKey; below using
   SharkSSLParseKey.exe public_key.pem

   Details:
    https://realtimelogic.com/ba/examples/xedge/readme.html#security
    https://realtimelogic.com/ba/doc/en/C/reference/html/SignEncZip.html
*/

/* Create the embedded key as follows: SharkSSLParseKey public_key.pem
   Keep the name 'zipPubKey', but insert produced data below.
*/
static const U8 zipPubKey[] =
{
   INSERT DATA HERE
};
