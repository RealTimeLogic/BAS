/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Embedded Web-Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: HttpCfg.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2008 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/*
 *  Posix -> epoll implementation
 */

#ifndef _HttpConfig_h
#include "../Posix/HttpCfg.h"
#include <sys/epoll.h>


#undef DISPATCHER_DATA
#undef CONNECTION_DISPATCHER_OBJ

struct SoDispCon;

typedef struct
{
   struct SoDispCon* con;
   U32 mask;
} SoDispConBucket;

typedef SoDispConBucket SoDispConBucketTab[256];

/* Max concurrent connections: 1024*256 */
#define BA_MAX_BUCKETS 1024

#define DISPATCHER_DATA \
  struct epoll_event * events;\
  DoubleList termList;\
  SoDispConBucketTab* bucket[BA_MAX_BUCKETS];\
  SoDispConBucket* freeList;\
  SoDispConBucket* freeListTail;\
  U16 bucketIx;\
  U16 nextId;\
  int maxevents;\
  int epfd;\
  int defaultPollDelay; \
  int pollDelay


#define CONNECTION_DISPATCHER_OBJ \
   DoubleLink dispatcherLink;U32 mask;BaBool streamIo;

/* Opt-in ownership policy; legacy epoll connections retain automatic close. */
#define SoDispCon_setStreamIo(o, enable) ((o)->streamIo = ((enable) != 0))

#define SoDisp_destructor _SoDisp_destructor
struct SoDisp;
void _SoDisp_destructor(struct SoDisp* o);
#define BaAddrinfo_connect BaAddrinfo_platConnect
int BaAddrinfo_platConnect(BaAddrinfo* addr, HttpSocket* s, U32 timeout);

#endif
