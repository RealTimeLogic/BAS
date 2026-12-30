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
 *   $Id: DeadProp.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2008
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef _DeadProp_h
#define _DeadProp_h

#include <SimpleXml.h>

typedef struct DeadProp
{
      SXmlRoot op;
      SXmlRoot* nr;
      U8* xmlRootBuf;
      SXmlNode* oprop;
      SXmlNode** nprops;
      SXmlNode* oPropIter; /* Used by getFirstPropName & getNextPropName */
      IoIntf* io;
      AllocatorIntf* alloc;
      char* propFileName;
      U16 npropsCursor;
      U16 npropsLen;
      BaBool noPropFile;
      BaBool elemRemoved;
} DeadProp;


void DeadProp_constructor(DeadProp* o, IoIntf* io, AllocatorIntf* alloc);
char* DeadProp_fname2PropFName(AllocatorIntf* alloc, const char* filename);
int DeadProp_mkPropDir(IoIntf* io, char* propFileName);
U8* DeadProp_readFile(IoIntf* io, AllocatorIntf* alloc,
                      const char* name, size_t* size);
int DeadProp_setFile(DeadProp* o, char* propFileName);
int DeadProp_save(DeadProp* o);
SXmlNode* DeadProp_getProp(DeadProp* o, const char* ns, const char* name);
int DeadProp_setProp(DeadProp* o, SXmlNode* nn, SXmlRoot* nr);
int DeadProp_removeProp(DeadProp* o, SXmlNode* nn, SXmlRoot* nr);
SXmlNode* DeadProp_getFirstProp(DeadProp* o);
SXmlNode* DeadProp_getNextProp(DeadProp* o);
void DeadProp_destructor(DeadProp* o);
#define DeadProp_getRoot(o) (&(o)->op)

#endif
