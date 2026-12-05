# Copyright (c) Real Time Logic LLC, 2006 - 2026.
# From the package root, install xlua with make -f xlua.mk install, then run
# make -C tools/csp. The compiler, linker and makefile generator go in bin/.
.DEFAULT_GOAL := BuildAll
root := ../..
BINDIR ?= $(root)/bin
bin := $(subst \,/,$(BINDIR))
windows := $(or $(filter Windows_NT,$(OS)),$(SystemRoot))

ifneq ($(windows),)
port := Windows
obj := .obj
exe := .exe
ifeq ($(origin CC),default)
CC := cl
endif
ifeq ($(origin CXX),default)
CXX := cl
endif
compile := /nologo /c $(if $(filter debug,$(build)),/Od /Z7 /MDd,/O2 /MD) \
           /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /DBA_BYTE_ORDER=BA_BYTE_ORDER_LITTLE_ENDIAN
cxxopts := /EHsc
defineflag := /D
incflag := /I
remove := cmd /d /c del /q
output := /Fe
linkflags := /nologo
copy = cmd /d /c copy /y "$(subst /,\,$<)" "$(subst /,\,$@)"
else
port := Posix
obj := .o
compile := -c $(if $(filter debug,$(build)),-O0 -g,-O2)
defineflag := -D
incflag := -I
remove := $(RM)
output := -o
copy = cp "$<" "$@"
endif

includes := $(addprefix $(incflag),$(root)/inc $(root)/inc/arch/$(port) $(root)/inc/arch/NET/$(port))
ifneq ($(wildcard $(root)/src/core/CspCompileCommon.c),)
# The full SDK supplies these individual components.
support := $(addprefix $(root)/src/core/,CspCompileCommon.c BaMimeTypes.c BaServerLib.c BufPrint.c)
link_support := CspCompileCommon$(obj)
else
# Use the public BWS implementations of the MIME lookup and CSP format checks.
support := $(root)/src/BWS.c
link_support := BWS$(obj)
support_flags := $(defineflag)BWS_CSP_TOOLS
endif
support_objs := $(addsuffix $(obj),$(basename $(notdir $(support))))

.PHONY: BuildAll install-generator
BuildAll: install-generator
	$(CC) $(compile) $(includes) $(CPPFLAGS) $(CFLAGS) $(support_flags) $(support)
	$(CXX) $(compile) $(cxxopts) $(includes) $(CPPFLAGS) $(CXXFLAGS) CspCompile.cpp CspLink.cpp
	$(CXX) $(linkflags) $(LDFLAGS) $(output)"$(bin)/CspCompile$(exe)" CspCompile$(obj) $(support_objs) $(LDLIBS)
	$(CXX) $(linkflags) $(LDFLAGS) $(output)"$(bin)/CspLink$(exe)" CspLink$(obj) $(link_support) $(LDLIBS)
	$(remove) CspCompile$(obj) CspLink$(obj) $(support_objs)

install-generator: $(bin)/CspMakeGen.lua $(bin)/CspMakeGen $(if $(windows),$(bin)/CspMakeGen.cmd)

$(bin):
ifneq ($(windows),)
	cmd /d /c mkdir "$(subst /,\,$@)"
else
	mkdir -p "$@"
endif

$(bin)/CspMakeGen.lua: CspMakeGen.lua | $(bin)
	$(copy)

$(bin)/CspMakeGen: CspMakeGen.sh | $(bin)
	$(copy)
ifeq ($(windows),)
	chmod +x "$@"
endif

$(bin)/CspMakeGen.cmd: CspMakeGen.cmd | $(bin)
	$(copy)
