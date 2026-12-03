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
 *   $Id: osfiles.c 7073 2026-12-03 03:25:01Z wini $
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

#include <lauxlib.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <limits.h>
#include <unistd.h>
#endif

static void setboolfield(lua_State* L, const char* name, int value)
{
   lua_pushboolean(L, value);
   lua_setfield(L, -2, name);
}
#define ITERDIR "BA_ITERDIR"

#ifdef _WIN32
#define S_IFMT _S_IFMT
#define S_IFDIR _S_IFDIR
#define S_IFCHR _S_IFCHR
#define S_IFIFO _S_IFIFO
#define S_IFREG _S_IFREG
#define S_IREAD _S_IREAD
#define S_IWRITE _S_IWRITE
#define S_IEXEC _S_IEXEC
#define S_IROTH _S_IREAD
#define S_IWOTH _S_IWRITE
#define S_IXOTH _S_IEXEC
#define __S_ISTYPE(mode, mask)  (((mode) & S_IFMT) == (mask))
#define S_ISDIR(mode)    __S_ISTYPE((mode), _S_IFDIR)
#define S_ISCHR(mode)    __S_ISTYPE((mode), _S_IFCHR)
#define S_ISBLK(mode)    0
#define S_ISREG(mode)    __S_ISTYPE((mode), _S_IFREG)
#define S_ISFIFO(mode)  __S_ISTYPE((mode), _S_IFIFO)
#define S_ISLNK(mode)  0
#define S_ISSOCK(mode)  0
#endif

static const char
*filetype(unsigned m)
{
   if (S_ISREG(m))	 return "regular";
   else if (S_ISLNK(m))	 return "link";
   else if (S_ISDIR(m))	 return "directory";
   else if (S_ISCHR(m))	 return "character device";
   else if (S_ISBLK(m))	 return "block device";
   else if (S_ISFIFO(m)) return "fifo";
   else if (S_ISSOCK(m)) return "socket";
   else		         return "?";
}

static int dir_gc(lua_State* L);


static int
l_dircreatemeta(lua_State  *L)
{
  luaL_newmetatable(L,ITERDIR);
  lua_pushliteral(L,"__gc");
  lua_pushcfunction(L, dir_gc);
  lua_settable(L,-3);
  lua_pop(L,1);
  return 0;
}

static void tabSetField (lua_State *L, const char *key, int value) {
  lua_pushinteger(L, value);
  lua_setfield(L, -2, key);
}

#ifdef _WIN32

static int pusherrstr(lua_State *L, int error)
{
   char buffer[256];
   lua_pushnil(L);
   if (FormatMessage(FORMAT_MESSAGE_IGNORE_INSERTS |
                     FORMAT_MESSAGE_FROM_SYSTEM,
                     NULL, error, 0, buffer, sizeof(buffer), NULL))
      lua_pushstring(L, buffer);
   else
      lua_pushfstring(L, "system error %d\n", error);
   return 2;
}

static const char*
fixpath(lua_State  *L, int ix)
{
   size_t l=0;
   luaL_Buffer B;
   const char *s = luaL_checklstring(L, ix, &l);
   size_t i;

   luaL_buffinit(L, &B);
   if (l) {
      while (l>1) /* remove trailing slash */
         if ((s[l-1] == '\\' || s[l-1] == '/') && s[l-2] !=':') l--;
         else break;
      for (i=0; i<l; ++i)  /* slash to slash */
         if (s[i]=='/' && s[i+1] != ' ')  luaL_addchar(&B,'\\');
         else luaL_addchar(&B,s[i]);
      if (l && s[l-1] == ':') luaL_addchar(&B,'\\'); /* need a slash */
   }
   luaL_pushresult(&B);
   lua_replace(L, ix);
   return lua_tostring(L,ix);
}

static int l_stat(lua_State  *L)
{
   const char* s = fixpath(L, 1);
   struct stat sb;
   char modestr[25]={0};

   if (stat(s,&sb)!=0) {
      lua_pushnil(L);
      lua_pushfstring(L,"%s - %s (%d)",s,strerror(errno), errno);
      return 2;
   }
   lua_newtable(L);
   lua_pushliteral(L,"name");
   lua_pushvalue(L,1);
   lua_rawset(L,-3);
   tabSetField(L,"dev",  sb.st_dev);
   tabSetField(L,"ino",  sb.st_ino);
   tabSetField(L,"atime",(int)sb.st_atime);
   tabSetField(L,"mtime",(int)sb.st_mtime);
   tabSetField(L,"ctime",(int)sb.st_ctime);
   tabSetField(L,"nlink",sb.st_nlink);
   tabSetField(L,"size", sb.st_size);
   tabSetField(L,"gid",  sb.st_gid);
   tabSetField(L,"uid",  sb.st_uid);
   tabSetField(L,"_mode",sb.st_mode);
   lua_pushstring(L, filetype(sb.st_mode));
   lua_setfield(L, -2, "type");
   switch ( sb.st_mode & S_IFMT ) {
      case S_IFCHR:  modestr[0] = 'c'; break;
      case S_IFDIR:  modestr[0] = 'd'; setboolfield(L,"isdir",  1);break;
      case S_IFREG:  modestr[0] = '-'; setboolfield(L,"isreg",  1);break;
      default:       modestr[0] = '?'; break;
   }
   /* Now the world permissions.  Owner and group permissions
   ** are not of interest to web clients.
   */

   modestr[1] = (char)(( sb.st_mode & S_IROTH ) ? 'r' : '-');
   modestr[2] = (char)(( sb.st_mode & S_IWOTH ) ? 'w' : '-');
   modestr[3] = (char)(( sb.st_mode & S_IXOTH ) ? 'x' : '-');
   modestr[4] = '\0';
   lua_pushstring(L, modestr);
   lua_setfield(L, -2, "mode");
   return 1;
}


struct dir_iter_data {
  HANDLE h;
  WIN32_FIND_DATA ff;
};

static int
dir_iter(lua_State  *L)
{
/* gettop() is 2, 1 is nil, 2 is the previous returned value
   do not know how this works */
  struct dir_iter_data* pd =
     (struct dir_iter_data*)lua_touserdata(L,lua_upvalueindex(2));
  if (!(pd && pd->h != (HANDLE)-1))
    return 0;

  lua_settop(L,0);
  lua_pushstring(L, pd->ff.cFileName);
  lua_pushvalue(L, lua_upvalueindex(1)); /* the directory */
  if (FindNextFile(pd->h, &pd->ff ) == 0) {
    FindClose( pd->h );
    pd->h = (HANDLE)-1;
  }
  return 2;
}

static int
dir_gc(lua_State  *L)
{
  struct dir_iter_data* pd =
     (struct dir_iter_data*)lua_touserdata(L,1);
  if (pd && pd->h != (HANDLE)-1) {
    FindClose(pd->h);
    pd->h = (HANDLE)-1;
  }
  return 0;
}


static int
l_files(lua_State  *L)
{
  struct dir_iter_data* pd;
  int l;
  char s[512];
  char* p;
  const char* t = fixpath(L, 1);

  l=lua_rawlen(L,1);    // stat does not like trailing slash
  luaL_argcheck(L, l > 0 , 1, "must be a directory1");
  if (l) {
    l=GetFullPathName(t,sizeof(s)-5,s,&p);
    luaL_argcheck(L, l > 0 && l < sizeof(s)-5, 1, "invalid or oversized directory");
    s[l]='\0';
  }

  if (l>1 && s[1] !=':' && s[l-1] =='\\') s[l-1] = '\0';
  luaL_argcheck(L,
    (GetFileAttributes(s) != INVALID_FILE_ATTRIBUTES && (GetFileAttributes(s) & FILE_ATTRIBUTE_DIRECTORY)),
                    1, "must be a directory2");
  if (s[l-1] !='\\') strcat(s,"\\"); /* put the slash back */

  lua_settop(L,1);
  lua_pushstring(L,s);     /* the name of the directory we scan */

  strcat(s,"*.*");

  pd = (struct dir_iter_data*)lua_newuserdata(L, sizeof(struct dir_iter_data));

  if ( (pd->h = FindFirstFile( s, &pd->ff )) == (HANDLE)-1)
     return pusherrstr(L,GetLastError());
  luaL_getmetatable(L,ITERDIR);
  lua_setmetatable(L,-2);
  lua_pushcclosure(L,dir_iter,2);
  return 1;
}

static int
l_fullpath(lua_State  *L)
{
  char* p;
  const char* t = fixpath(L, 1);
  char s[512];

  int l=lua_rawlen(L,1);
  luaL_argcheck(L, l > 0 , 1, "must be a directory");
  l=GetFullPathName(t, sizeof(s) - 1, s, &p);
  if (!l) return pusherrstr(L,GetLastError());
  if (l >= sizeof(s) - 1)
    luaL_error(L, "fullpath: %s would be too large", t);
  lua_pushlstring(L, s, l);
  return 1;
}


#else

static int
pusherrstr(lua_State *L, int error, const char* info)
{
  lua_pushnil(L);
  if (info==NULL)
    lua_pushstring(L, strerror(error));
  else
    lua_pushfstring(L, "%s: %s", info, strerror(error));
  lua_pushnumber(L, error);
  return 3;
}



static int
l_stat(lua_State  *L)
{
   const char* s = luaL_checkstring(L, 1);
   struct stat sb;
   char modestr[25]={0};

   if (stat(s,&sb)!=0) {
      lua_pushnil(L);
      lua_pushfstring(L,"%s - %s (%d)",s,strerror(errno), errno);
      return 2;
   }
   lua_newtable(L);
   {
      char buf[PATH_MAX+2];   /* pray that is big enough */
      char* p = realpath(s, buf);
      if (!p) return pusherrstr(L, errno, s);
      lua_pushliteral(L,"name");
      lua_pushstring(L, p);
   }
   lua_rawset(L,-3);
   tabSetField(L,"dev",  sb.st_dev);
   tabSetField(L,"ino",  sb.st_ino);
   tabSetField(L,"atime",sb.st_atime);
   tabSetField(L,"mtime",sb.st_mtime);
   tabSetField(L,"ctime",sb.st_ctime);
   tabSetField(L,"nlink",sb.st_nlink);
   tabSetField(L,"size", sb.st_size);
   tabSetField(L,"gid",  sb.st_gid);
   tabSetField(L,"uid",  sb.st_uid);
   tabSetField(L,"_mode",sb.st_mode);
   lua_pushstring(L, filetype(sb.st_mode));
   lua_setfield(L, -2, "type");
   switch ( sb.st_mode & S_IFMT ) {
      case S_IFIFO:  modestr[0] = 'p'; break;
      case S_IFCHR:  modestr[0] = 'c'; break;
      case S_IFDIR:  modestr[0] = 'd'; setboolfield(L,"isdir",  1);break;
      case S_IFBLK:  modestr[0] = 'b'; break;
      case S_IFREG:  modestr[0] = '-'; setboolfield(L,"isreg",  1);break;
      case S_IFSOCK: modestr[0] = 's'; break;
      case S_IFLNK:  modestr[0] = 'l'; break;
      default:       modestr[0] = '?'; break;
   }
   /* Now the world permissions.  Owner and group permissions
   ** are not of interest to web clients.
   */
   modestr[1] = (char)(( sb.st_mode & S_IROTH ) ? 'r' : '-');
   modestr[2] = (char)(( sb.st_mode & S_IWOTH ) ? 'w' : '-');
   modestr[3] = (char)(( sb.st_mode & S_IXOTH ) ? 'x' : '-');
   modestr[4] = '\0';
   lua_pushstring(L, modestr);
   lua_setfield(L, -2, "mode");
   return 1;
}


static int
dir_gc(lua_State* L)
{
  DIR** pd = (DIR**)lua_touserdata(L, 1);

  if (pd && pd[0]) {
    closedir(*pd);
    *pd=NULL;
  }
  return 0;
}

static int
dir_iter(lua_State  *L)
{
  /* gettop() is 2, 1 is nil, 2 is the previous returned value
     do not know how this works */

  DIR** pd = (DIR**)lua_touserdata(L,lua_upvalueindex(2));
  struct dirent *entry;
  if (!pd || !*pd) {
    return 0;
  }
  lua_settop(L,0);
  entry = readdir(*pd);
  if (!entry) {
    closedir(*pd);
    *pd=NULL;
    lua_pushnil(L);
    lua_replace(L, lua_upvalueindex(2));
    lua_pushnil(L);
    return 1;
  }
  lua_pushstring(L,entry->d_name);
  #if 0
  fprintf(stderr,"**entry %s\n", entry->d_name) ;
  #endif
  lua_pushvalue(L, lua_upvalueindex(1)); /* the directory  name */
  return 2;
}

static int
l_files(lua_State *L)			/** files([path]) */
{
  const char *path = luaL_optstring(L, 1, ".");
  DIR* d;
  DIR** pd;
  struct stat sb;

  luaL_argcheck(L, stat(path,&sb)==0 &&  (sb.st_mode & S_IFMT) == S_IFDIR,
	  1, "must be a directory");
  d = opendir(path);
  if (d == NULL) return pusherrstr(L, errno, path);
  else {
    lua_settop(L, 1);
    {
      char buf[PATH_MAX+5];
      char* p = realpath(path, buf);
      if (!p) { closedir(d); return pusherrstr(L, errno, path); }
      strcat(p,"/");
      lua_pushstring(L, p);
    }
    pd = (DIR **)lua_newuserdata(L, sizeof(d));
    *pd = d;
    luaL_getmetatable(L,ITERDIR);
    lua_setmetatable(L,-2);
    lua_pushcclosure(L, dir_iter, 2);
    return 1;
  }
}

static int
l_fullpath(lua_State *L)
{
   char buf[PATH_MAX+2];   /* pray that it is big enough */
   const char *path = luaL_checkstring(L, 1);
   char* p = realpath(path, buf);
   if (!p) return pusherrstr(L, errno, path);
   lua_pushstring(L, p);
   return 1;
}

#endif


static const luaL_Reg exsyslib[] = {
   {"stat",      l_stat},
   {"files",     l_files},
  {"fullpath",  l_fullpath},
   {NULL, NULL}
};


void xluaOpenOS(lua_State* L)
{
   l_dircreatemeta(L);
   lua_getglobal(L, "os");
   luaL_setfuncs(L, exsyslib, 0);
   lua_pop(L, 1);
}
