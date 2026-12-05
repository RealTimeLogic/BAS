# Copyright (c) Real Time Logic LLC, 2026.
# GNU Make build for the BAS command-line interpreter.
# See tools/xlua/README.md for prerequisites, plugins and cross builds.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
# GNU Make 3.81 on Windows prepends CURDIR to drive-qualified arguments to abspath.
makefile := $(subst \,/,$(lastword $(MAKEFILE_LIST)))
root := $(patsubst %/,%,$(dir $(if $(findstring :/,$(makefile)),$(makefile),$(abspath $(makefile)))))
hostdir := $(root)/tools/xlua
BASRESOURCEDIR ?= $(if $(BASRESDIR),$(BASRESDIR),$(root)/../BAS-Resources)
LPEGDIR ?= $(root)/../LPeg
PROTOBUFDIR ?= $(root)/../lua-protobuf
CBORDIR ?= $(root)/../CBOR

ifeq ($(OS),Windows_NT)
host_os := Windows
else ifdef SystemRoot
host_os := Windows
else
host_os := $(shell uname -s)
endif
XLUA_TARGET ?= $(if $(filter QNX,$(OS)),QNX,$(host_os))
DEBUG ?= $(if $(filter debug,$(build)),1,0)
XLUA_MDNS ?= 1
XLUA_DEBUGGER ?= 1
XLUA_MODULE_INTERFACE ?= 1
BA_USE_POLL ?= $(if $(filter QNX,$(XLUA_TARGET)),1,0)
BA_USE_EPOLL ?= 0

sources := $(addprefix $(hostdir)/,xlua.c host.c osfiles.c resources.c)
includes := $(root)/inc
defines := BA_ENABLE_MDNS=$(XLUA_MDNS) BA_ENABLE_MDNS_LUA=$(XLUA_MDNS) \
           BA_ENABLE_LUA_DEBUGGER=$(XLUA_DEBUGGER) MAKO_ENABLE_LUA_MODULE_INTERFACE=$(XLUA_MODULE_INTERFACE)
ifeq ($(XLUA_TARGET),Windows)
port := Windows
disk := windows
ext := .obj
exe := .exe
ifeq ($(origin CC),default)
CC := cl
endif
options := /nologo /std:c11 /bigobj $(if $(filter 1,$(DEBUG)),/Od /Z7 /MDd /D_DEBUG,/O2 /MD /DNDEBUG)
defines += WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS BA_BYTE_ORDER=BA_BYTE_ORDER_LITTLE_ENDIAN
libs := ws2_32.lib bcrypt.lib advapi32.lib user32.lib
arch := $(or $(VSCMD_ARG_TGT_ARCH),$(Platform),$(ARC),native)
else
port := Posix
disk := posix
ext := .o
options := $(if $(filter 1,$(DEBUG)),-O0 -g,-O2 -DNDEBUG)
defines += BA_FILE_OFFSET_BITS=64
ifneq ($(strip $(BA_BYTE_ORDER)),)
defines += BA_BYTE_ORDER=$(BA_BYTE_ORDER)
endif
ifeq ($(XLUA_TARGET),QNX)
ifeq ($(origin CC),default)
CC := qcc
endif
QNX_VARIANT ?= gcc_ntox86_64
options += -V$(QNX_VARIANT)
linkopts := -V$(QNX_VARIANT)
depflags = -Wp,-MMD,$@.d -Wp,-MP -Wp,-MT,$@ -Wp,-MF,$@.d
defines += BA_QNX _QNX_SOURCE _POSIX_C_SOURCE=200809L BA_HAVE_IPV6_MULTICAST_MEMBERSHIP=0 LUA_USE_LINUX
libs := -lsocket -lm
arch := $(QNX_VARIANT)
else
ifneq ($(strip $(CROSS_COMPILE)),)
ifeq ($(origin CC),default)
CC := $(CROSS_COMPILE)gcc
endif
endif
options += -pthread
libs := -pthread -lm
ifeq ($(XLUA_TARGET),Darwin)
defines += _OSX_ LUA_USE_MACOSX
else ifeq ($(XLUA_TARGET),Linux)
defines += LUA_USE_LINUX
linkopts := -Wl,-E
libs += -ldl
else
$(error Unknown XLUA_TARGET=$(XLUA_TARGET). Select Linux, Darwin, Windows or QNX)
endif
arch := $(shell $(CC) -dumpmachine)
endif
endif

XLUA_OBJROOT ?= $(root)/obj/xlua
ODIR ?= $(XLUA_OBJROOT)/$(XLUA_TARGET)-$(arch)-$(if $(filter 1,$(DEBUG)),debug,release)
program := $(ODIR)/xlua$(exe)
netinc := $(port)
dispatcher := generic
ifeq ($(BA_USE_POLL)$(BA_USE_EPOLL),11)
$(error Select only one of BA_USE_POLL and BA_USE_EPOLL)
endif
ifeq ($(BA_USE_POLL),1)
netinc := poll
dispatcher := poll
defines += BA_USE_POLL=1
endif
ifeq ($(BA_USE_EPOLL),1)
ifneq ($(XLUA_TARGET),Linux)
$(error BA_USE_EPOLL=1 requires a Linux target)
endif
netinc := epoll
dispatcher := epoll
defines += BA_USE_EPOLL=1
endif
ifeq ($(port)-$(netinc),Windows-poll)
$(error BA_USE_POLL=1 requires a POSIX target)
endif
includes += $(root)/inc/arch/$(port) $(root)/inc/arch/NET/$(netinc) $(ODIR)

ifneq ($(wildcard $(root)/amalgamation/BAS.c),)
sharkssl_make_dir := $(root)/examples/MakoServer/make
SHARKSSL_CRYPTO_DIR := $(root)/src/plugins/SharkSSL/src/crypto
sources += $(root)/amalgamation/BAS.c
sqlwrap := $(root)/xrc/sql
opcua := $(wildcard $(root)/xrc/lua/opcua/opcua_ns0_full.c)
ifeq ($(XLUA_MDNS),1)
sources += $(root)/xrc/misc/BamDNS.c
endif
ifeq ($(XLUA_MODULE_INTERFACE),1)
includes += $(root)/examples/MakoServer/src/lua/internal
endif
else
sharkssl_make_dir := $(root)
SHARKSSL_CRYPTO_DIR := $(root)/src/crypto
# Desktop backends shipped in the public package.
SHARKSSL_BACKENDS := X64_GCC ARM64_GCC X86_MSVC X64_MSVC
sources += $(root)/src/BAS.c $(root)/src/arch/$(port)/ThreadLib.c \
           $(root)/src/arch/NET/$(dispatcher)/SoDisp.c $(root)/src/DiskIo/$(disk)/BaFile.c
sqlwrap := $(root)/src
opcua := $(wildcard $(root)/inc/opcua_module.h)
endif
ifeq ($(XLUA_MDNS),1)
sources += $(root)/src/arch/NET/BamDNS-Sock.c
endif

# A plugin's sources and companion VM modules always use the same selection.
# Look for the plugin marker only when a source directory is configured.
present = $(if $(strip $(1)),$(wildcard $(1)/$(2)))
# Print each plugin decision when Make reads the build configuration.
report = $(info $(if $(1),Including,Excluding) $(2))
lpeg := $(if $(call present,$(LPEGDIR),lpcode.c),$(LPEGDIR))
protobuf := $(if $(call present,$(PROTOBUFDIR),pb.c),$(PROTOBUFDIR))
cbor := $(if $(and $(lpeg),$(call present,$(CBORDIR),cbor_c.c)),$(CBORDIR))
SQLITEDIR ?= $(sqlwrap)
sqlite := $(if $(NO_SQL),,$(call present,$(SQLITEDIR),sqlite3.c))
BA_ENABLE_LUA_OPCUA ?= $(if $(and $(opcua),$(wildcard $(BASRESOURCEDIR)/src/opcua/api.lua)),1,0)
ifeq ($(filter x0 x1 x2 x3,x$(BA_ENABLE_LUA_OPCUA)),)
$(error BA_ENABLE_LUA_OPCUA must be 0, 1, 2 or 3)
endif
ifneq ($(words $(BA_ENABLE_LUA_OPCUA)),1)
$(error Select a single BA_ENABLE_LUA_OPCUA profile)
endif
$(foreach flag,DEBUG XLUA_MDNS XLUA_DEBUGGER XLUA_MODULE_INTERFACE BA_USE_POLL BA_USE_EPOLL,$(if $(filter x0 x1,x$($(flag))),,$(error $(flag) must be 0 or 1)))
ifneq ($(call present,$(root),MyCustomBindings.c),)
XLUA_CUSTOM_SOURCES ?= $(root)/MyCustomBindings.c $(root)/MyCustomBindings_wrap.c
XLUA_OPEN_BINDINGS ?= luaopen_cpu
endif
$(call report,$(XLUA_OPEN_BINDINGS),custom Lua bindings)
$(call report,$(lpeg),LPeg)
$(call report,$(protobuf),Lua Protobuf)
$(call report,$(cbor),CBOR$(if $(and $(call present,$(CBORDIR),cbor_c.c),$(if $(lpeg),,1)), (requires LPeg)))
$(call report,$(sqlite),SQLite)
ifeq ($(BA_ENABLE_LUA_OPCUA),2)
$(info Including externally linked OPC UA (profile 2))
else
$(call report,$(filter 1 3,$(BA_ENABLE_LUA_OPCUA)),bundled OPC UA (profile $(BA_ENABLE_LUA_OPCUA)))
endif
$(call report,$(filter 1,$(XLUA_MDNS)),mDNS)
$(call report,$(filter 1,$(XLUA_DEBUGGER)),Lua debugger)
$(call report,$(filter 1,$(XLUA_MODULE_INTERFACE)),Mako binary module interface)

defines += BA_ENABLE_LUA_OPCUA=$(BA_ENABLE_LUA_OPCUA)
ifneq ($(lpeg),)
sources += $(wildcard $(lpeg)/lp*.c)
defines += BA_ENABLE_LUA_LPEG=1
endif
ifneq ($(protobuf),)
sources += $(protobuf)/pb.c
defines += BA_ENABLE_LUA_PROTOBUF=1
endif
ifneq ($(cbor),)
sources += $(cbor)/cbor_c.c $(cbor)/dnf.c
defines += BA_ENABLE_LUA_CBOR=1
endif
ifneq ($(sqlite),)
sources += $(sqlwrap)/luasql.c $(sqlwrap)/ls_sqlite3.c $(sqlite)
includes += $(SQLITEDIR)
defines += XLUA_SQLITE=1 SQLITE_OMIT_LOAD_EXTENSION=1 SQLITE_ENABLE_FTS5
endif
ifneq ($(XLUA_OPEN_BINDINGS),)
defines += XLUA_OPEN_BINDINGS=$(XLUA_OPEN_BINDINGS)
endif
sources += $(XLUA_CUSTOM_SOURCES)

# Prefer the SDK's native Windows utilities (also shipped alongside make.exe).
# Standalone public builds can supply the same tools on PATH.
ifeq ($(host_os),Windows)
SHELL := $(subst \,/,$(or $(COMSPEC),cmd.exe))
tool_dir := $(firstword $(foreach d,$(root)/bin $(patsubst %/,%,$(dir $(MAKE))) $(subst \,/,$(BAROOT))/bin,$(if $(wildcard $(d)/sed.exe),$(d))))
tool = $(if $(tool_dir),$(tool_dir)/$(1).exe,$(1))
cd_dir := cd /d
make_dir = cmd /d /c "mkdir "$(call winpath,$(1))" 2>nul & if exist "$(call winpath,$(1))\." (exit /b 0) else (exit /b 1)"
# Convert paths at the point where a cmd.exe built-in receives them.
winpath = $(subst /,\,$(1))
# Preserve the destination timestamp when the generated contents match.
replace = cmd /d /c "fc /b "$(call winpath,$(1))" "$(call winpath,$(2))" >nul 2>&1 && (del /q "$(call winpath,$(1))") || (move /y "$(call winpath,$(1))" "$(call winpath,$(2))" >nul)"
else
tool = $(1)
cd_dir := cd
make_dir = mkdir -p "$(1)"
# Preserve the destination timestamp when the generated contents match.
replace = if cmp -s "$(1)" "$(2)"; then rm -f "$(1)"; else mv -f "$(1)" "$(2)"; fi
endif
# GNU Make 3.81 already receives absolute Windows paths in drive-letter form.
abs_path = $(if $(findstring :/,$(1)),$(1),$(abspath $(1)))
SED ?= $(call tool,sed)
ZIP_TOOL ?= $(call tool,zip)

# Give Mako's selector the same target flags used to compile xlua. It adds
# the selected defines to CFLAGS, C adapters to SOURCE, and rules for assembly.
prefix := $(if $(filter Windows,$(XLUA_TARGET)),/,-)
MFT := $(prefix)D
O := $(ext)
SHARKSSL_INCLUDE_DIR := $(root)/inc
override CFLAGS := $(options) $(addprefix $(MFT),$(defines)) $(addprefix $(prefix)I,$(includes)) $(CPPFLAGS) $(CFLAGS)
include $(sharkssl_make_dir)/SharkSslAsm.mk
ifeq ($(XLUA_TARGET)-$(SHARKSSL_BACKEND),QNX-X64_GCC)
# QNX x64 startup objects lack the stack note used by the assembly objects.
linkopts += -Wl,-z,noexecstack
endif
sources += $(addprefix $(SHARKSSL_BACKEND_DIR)/,$(SOURCE))
c_objects := $(addprefix $(ODIR)/,$(addsuffix $(ext),$(basename $(notdir $(sources)))))
objects := $(c_objects) $(SHARKSSL_ASM_OBJS)
ifneq ($(words $(objects)),$(words $(sort $(objects))))
$(error Each xlua source must have a distinct filename)
endif
export XLUA_BUILD_CONFIG := $(CC) | $(CFLAGS) | $(SHARKSSL_MASM) $(SHARKSSL_ASFLAGS) $(SHARKSSL_SELECTED_ASM) | $(linkopts) $(LDFLAGS) $(libs) $(LDLIBS) | $(sources)
config := $(ODIR)/config.txt
vmconfig := $(ODIR)/resources.txt
$(SHARKSSL_STAMP): | $(ODIR)
$(objects): $(SHARKSSL_STAMP) $(config)

# Native Windows Make 3.81 compares file times in whole seconds. When settings
# change, explicitly invalidate consumers even if two builds share a timestamp.
saved_setting = $(if $(wildcard $(1)),$(shell $(call tool,cat) $(1)))
# cmd.exe writes NAME=value, while the POSIX recipe writes only the value.
setting_value = $(if $(filter Windows,$(host_os)),$(1)=)$($(1))
ifneq ($(call saved_setting,$(config)),$(call setting_value,XLUA_BUILD_CONFIG))
$(config) $(objects) $(program): FORCE
endif

.PHONY: all install FORCE
all: $(program)

$(ODIR):
	@$(call make_dir,$@)

$(config): setting := XLUA_BUILD_CONFIG
$(vmconfig): setting := XLUA_VM_CONFIG
$(config) $(vmconfig): | $(ODIR)
ifeq ($(host_os),Windows)
	@cmd /d /c "set $(setting)>"$(call winpath,$@.tmp)""
else
	@printf '%s\n' "$$$(setting)" > "$@.tmp"
endif
	@$(call tool,mv) -f "$@.tmp" "$@"

include $(hostdir)/resources.mk
$(ODIR)/resources$(ext): $(ODIR)/vm-data.h

# Explicit prerequisites keep source selection independent of VPATH ordering.
$(foreach src,$(sources),$(eval $(ODIR)/$(basename $(notdir $(src)))$(ext): $(src)))
source_for_object = $(filter %/$*.c $*.c,$(sources))
ifeq ($(XLUA_TARGET),Windows)
# Convert the compiler JSON include list into prerequisites, escaping Make path characters.
$(c_objects): $(ODIR)/%.obj: $(root)/xlua.mk
	$(CC) $(CFLAGS) /sourceDependencies "$@.json" /c "$(source_for_object)" /Fo"$@"
	@"$(SED)" -n -e "/\x22Includes\x22: *\[/,/^ *\]/{" \
	    -e "s|^ *\x22\(.*\)\x22,* *$$|\1|" -e "t header" -e "b" -e ":header" \
	    -e "s|\\\\|/|g" -e "s/ /\\ /g" -e "s/#/\\#/g" -e "s/[$$]/$$$$/g" \
	    -e "s|.*|$@: &\n&:|p" -e "}" "$@.json" > "$@.d"

$(program): $(objects)
	link /nologo /incremental:no $(if $(filter 1,$(DEBUG)),/debug) $(LDFLAGS) /out:"$@" $(objects) $(libs) $(LDLIBS)
else
depflags ?= -MMD -MP -MF "$@.d" -MT "$@"
$(c_objects): $(ODIR)/%.o: $(root)/xlua.mk
	$(CC) $(CFLAGS) $(depflags) -c "$(source_for_object)" -o "$@"

$(program): $(objects)
	$(CC) $(linkopts) $(LDFLAGS) -o "$@" $(objects) $(libs) $(LDLIBS)
endif
-include $(addsuffix .d,$(c_objects))

# The SDK invokes install only for host tools. Cross builds use all.
ifneq ($(filter install,$(MAKECMDGOALS)),)
ifneq ($(strip $(CROSS_COMPILE) $(filter-out $(host_os),$(XLUA_TARGET))),)
$(error Build a cross-target xlua with the default target; install is for host tools)
endif
endif
install: $(program)
	@$(call make_dir,$(root)/bin)
	@$(call tool,cp) -p "$(program)" "$(root)/bin/xlua$(exe).tmp"
	@$(call replace,$(root)/bin/xlua$(exe).tmp,$(root)/bin/xlua$(exe))
