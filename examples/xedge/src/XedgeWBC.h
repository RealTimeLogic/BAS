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
 *   $Id: XedgeWBC.h 7038 2026-11-30 20:47:21Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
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

/*
  Push the primary secret key material as a Lua string. 

  We utilize White-box Cryptography (WBC) to obfuscate the secret
  key material. The Lua TPM (Trusted Platform Module)
  implementation doesn't require a specific fixed secret key; the
  only requirement is that a pre-selected, randomly chosen number
  remains consistent across reboots. This ensures persistence
  without exposing the actual key.

  The transformation applied below uses an S-box substitution
  technique to obscure the key's value, adding an extra layer of
  protection.
*/

baAssert(sizeof(ENCRYPTIONKEY) > 255); /* ENCRYPTIONKEY too short */
luaL_Buffer b;
size_t i;
U8* transformedKey = (U8*)luaL_buffinitsize(L,&b,sizeof(ENCRYPTIONKEY));
for (i = 0; i < sizeof(ENCRYPTIONKEY); i++) {
   /* Apply S-box substitution; This would crash if ENCRYPTIONKEY < 256 */
   transformedKey[i] = ENCRYPTIONKEY[ENCRYPTIONKEY[i]];
   transformedKey[i] = transformedKey[i] ^ ENCRYPTIONKEY[i];
}
luaL_addsize(&b, sizeof(ENCRYPTIONKEY));
luaL_pushresult(&b);
