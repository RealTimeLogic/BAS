/**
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
 *   $Id: SharkSslMLDSAKeccak_X64.inc 7256 2026-12-22 23:07:12Z gianluca $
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

/**
 * FIPS 202, sections 3.2 and 3.3. One vector holds the same word of
 * four or eight sponges. Include once per vector width. The caller
 * supplies the state, the round constants and the vector operations.
 */
#define MLD_XOR3(a,b,c) MLD_TERNARY(a, b, c, 0x96)
#define MLD_CHI(a,b,c)  MLD_TERNARY(a, b, c, 0xd2)
#define MLD_PI(a,b,d,r) (a) = MLD_ROL(MLD_XOR(b, d), r)
#define MLD_ROW(a,b,c,d,e) do { \
   MLD_VECTOR u = (a), v = (b); \
   (a) = MLD_CHI(u, v, c); \
   (b) = MLD_CHI(v, c, d); \
   (c) = MLD_CHI(c, d, e); \
   (d) = MLD_CHI(d, e, u); \
   (e) = MLD_CHI(e, u, v); \
} while (0)

MLD_512_ENTRY void MLD_PERMUTE(MLD_VECTOR *state, const U64 *table)
{
   U32 round;
   MLD_VECTOR a00 = state[0],  a10 = state[1],  a20 = state[2],  a30 = state[3],  a40 = state[4];
   MLD_VECTOR a01 = state[5],  a11 = state[6],  a21 = state[7],  a31 = state[8],  a41 = state[9];
   MLD_VECTOR a02 = state[10], a12 = state[11], a22 = state[12], a32 = state[13], a42 = state[14];
   MLD_VECTOR a03 = state[15], a13 = state[16], a23 = state[17], a33 = state[18], a43 = state[19];
   MLD_VECTOR a04 = state[20], a14 = state[21], a24 = state[22], a34 = state[23], a44 = state[24];

   for (round = 0; round < 24; ++round)
   {
      MLD_VECTOR c0 = MLD_XOR3(MLD_XOR(a00, a01), MLD_XOR(a02, a03), a04);
      MLD_VECTOR c1 = MLD_XOR3(MLD_XOR(a10, a11), MLD_XOR(a12, a13), a14);
      MLD_VECTOR c2 = MLD_XOR3(MLD_XOR(a20, a21), MLD_XOR(a22, a23), a24);
      MLD_VECTOR c3 = MLD_XOR3(MLD_XOR(a30, a31), MLD_XOR(a32, a33), a34);
      MLD_VECTOR c4 = MLD_XOR3(MLD_XOR(a40, a41), MLD_XOR(a42, a43), a44);
      MLD_VECTOR d0 = MLD_XOR(c4, MLD_ROL(c1, 1));
      MLD_VECTOR d2 = MLD_XOR(c1, MLD_ROL(c3, 1));
      MLD_VECTOR d4 = MLD_XOR(c3, MLD_ROL(c0, 1));
      MLD_VECTOR d1 = MLD_XOR(c0, MLD_ROL(c2, 1));
      MLD_VECTOR d3 = MLD_XOR(c2, MLD_ROL(c4, 1));
      MLD_VECTOR t = a10;

      a00 = MLD_XOR(a00, d0);
      MLD_PI(a10, a11, d1, 44);
      MLD_PI(a11, a41, d4, 20);
      MLD_PI(a41, a24, d2, 61);
      MLD_PI(a24, a42, d4, 39);
      MLD_PI(a42, a04, d0, 18);
      MLD_PI(a04, a20, d2, 62);
      MLD_PI(a20, a22, d2, 43);
      MLD_PI(a22, a32, d3, 25);
      MLD_PI(a32, a43, d4, 8);
      MLD_PI(a43, a34, d3, 56);
      MLD_PI(a34, a03, d0, 41);
      MLD_PI(a03, a40, d4, 27);
      MLD_PI(a40, a44, d4, 14);
      MLD_PI(a44, a14, d1, 2);
      MLD_PI(a14, a31, d3, 55);
      MLD_PI(a31, a13, d1, 45);
      MLD_PI(a13, a01, d0, 36);
      MLD_PI(a01, a30, d3, 28);
      MLD_PI(a30, a33, d3, 21);
      MLD_PI(a33, a23, d2, 15);
      MLD_PI(a23, a12, d1, 10);
      MLD_PI(a12, a21, d2, 6);
      MLD_PI(a21, a02, d0, 3);
      MLD_PI(a02, t, d1, 1);

      MLD_ROW(a00, a10, a20, a30, a40);
      MLD_ROW(a01, a11, a21, a31, a41);
      MLD_ROW(a02, a12, a22, a32, a42);
      MLD_ROW(a03, a13, a23, a33, a43);
      MLD_ROW(a04, a14, a24, a34, a44);
      a00 = MLD_XOR(a00, MLD_BROADCAST((S64)table[round]));
   }
   state[0] = a00;  state[1] = a10;  state[2] = a20;  state[3] = a30;  state[4] = a40;
   state[5] = a01;  state[6] = a11;  state[7] = a21;  state[8] = a31;  state[9] = a41;
   state[10] = a02; state[11] = a12; state[12] = a22; state[13] = a32; state[14] = a42;
   state[15] = a03; state[16] = a13; state[17] = a23; state[18] = a33; state[19] = a43;
   state[20] = a04; state[21] = a14; state[22] = a24; state[23] = a34; state[24] = a44;
   _mm256_zeroupper();
}
#undef MLD_ROW
#undef MLD_PI
#undef MLD_CHI
#undef MLD_XOR3
#undef MLD_PERMUTE
#undef MLD_VECTOR
#undef MLD_TERNARY
#undef MLD_XOR
#undef MLD_ROL
#undef MLD_BROADCAST
