# Copyright (c) Real Time Logic LLC, 2026.
# Map source files to their names in the embedded VM.
srcdir := $(BASRESOURCEDIR)/src
core := $(srcdir)/core/.lua
stage := $(ODIR)/vm-stage
vmzip := $(ODIR)/vm.zip
ifeq ($(wildcard $(core)/socket.lua),)
$(error Set BASRESOURCEDIR to the matching BAS-Resources checkout (looked in $(BASRESOURCEDIR)))
endif

# Recurse only into directories. The SDK resource trees use Make-safe names.
tree = $(wildcard $(1)/$(2)) $(foreach sub,$(wildcard $(1)/*/),$(call tree,$(patsubst %/,%,$(sub)),$(2)))
# Record the archive name and the file that will supply its contents.
define resource
vm_names += $(1)
vm_inputs += $(2)
vm_source.$(1) := $(2)
endef
# Register matching files under the same relative paths in the archive.
add_tree = $(foreach f,$(call tree,$(1),$(3)),$(eval $(call resource,$(2)/$(patsubst $(1)/%,%,$(f)),$(f))))

$(call add_tree,$(core),.lua,*.lua)
$(eval $(call resource,.certificate/cacert.shark,$(srcdir)/core/.certificate/cacert.shark))
ifneq ($(lpeg),)
$(eval $(call resource,.lua/re.lua,$(lpeg)/re.lua))
endif
ifneq ($(protobuf),)
$(foreach f,protoc.lua serpent.lua,$(eval $(call resource,.lua/$(f),$(protobuf)/$(f))))
$(call add_tree,$(srcdir)/sparkplug,.lua,*.lua)
$(eval $(call resource,.lua/sparkplug_b.proto,$(srcdir)/sparkplug/sparkplug_b.proto))
endif
ifneq ($(cbor),)
$(eval $(call resource,.lua/org/conman/cbor_s.lua,$(cbor)/cbor_s.lua))
endif

opcroot := $(srcdir)/opcua
ifneq ($(filter 1 3,$(BA_ENABLE_LUA_OPCUA)),)
ifeq ($(wildcard $(opcroot)/api.lua),)
$(error Missing OPC UA resources in $(opcroot))
endif
ifeq ($(BA_ENABLE_LUA_OPCUA),1)
$(call add_tree,$(opcroot),.lua/opcua,*.lua)
else
# Each manifest line names one directory followed by filename exclusion globs.
minlist := $(BASRESOURCEDIR)/build/opcua-min.txt
ifeq ($(wildcard $(minlist)),)
$(error Missing OPC UA minimal profile manifest $(minlist))
endif
# Quoted arguments to $(shell) fail in the SDK's native GNU Make 3.81.
minrows := $(shell $(SED) -e s/[[:space:]][[:space:]]*/:/g $(minlist))
ifeq ($(strip $(minrows)),)
$(error Cannot read any OPC UA minimal profile entries from $(minlist))
endif
# Resolve the first word of a minimal-profile entry against the OPC UA source root.
min_dir = $(opcroot)$(if $(filter-out .,$(firstword $(1))),/$(firstword $(1)))
# Apply the rest of the entry as exclusion patterns within that directory.
min_files = $(filter-out $(foreach pat,$(wordlist 2,$(words $(1)),$(1)),$(wildcard $(call min_dir,$(1))/$(pat))),$(wildcard $(call min_dir,$(1))/*.lua))
$(foreach row,$(minrows),$(if $(wildcard $(call min_dir,$(subst :, ,$(row)))/*.lua),,$(error Empty OPC UA directory in $(minlist): $(row))))
$(foreach row,$(minrows),$(foreach f,$(call min_files,$(subst :, ,$(row))),$(eval $(call resource,.lua/opcua/$(patsubst $(opcroot)/%,%,$(f)),$(f)))))
endif
endif

ifneq ($(words $(vm_names)),$(words $(sort $(vm_names))))
$(error Duplicate path in xlua VM resources)
endif
vm_names := $(sort $(vm_names))
export XLUA_VM_CONFIG := $(BASRESOURCEDIR) | $(lpeg) | $(protobuf) | $(cbor) | $(BA_ENABLE_LUA_OPCUA) | $(XLUA_LUA_DIR) | $(vm_names)
# All module destinations retain the source basename, including the single-file
# plugins. Copy each directory's selection in one invocation when repacking.
vm_dirs := $(sort $(dir $(vm_names)))
# Return the quoted inputs that share one archive directory.
sources_in = $(foreach name,$(vm_names),$(if $(filter $(1),$(dir $(name))),"$(vm_source.$(name))"))

# Emit the rule that copies the selected inputs into one staging directory.
define stage_dir
	@$(call make_dir,$(stage)/$(1))
	@$(call tool,cp) -pf $(strip $(call sources_in,$(1))) "$(stage)/$(1)."

endef

# Old staged files from other configurations are ignored. Pass names to zip
# on stdin so large plugin selections fit Windows command-line limits.
vm_list := $(ODIR)/vm.lst
export XLUA_VM_MEMBERS := $(vm_names)
ifneq ($(call saved_setting,$(vmconfig)),$(call setting_value,XLUA_VM_CONFIG))
$(vmconfig) $(vm_list) $(vmzip) $(ODIR)/vm-data.h $(ODIR)/resources$(ext) $(program): FORCE
endif
$(vm_list): $(vmconfig) $(hostdir)/resources.mk | $(ODIR)
ifeq ($(host_os),Windows)
	@cmd /d /c "set XLUA_VM_MEMBERS>"$(call winpath,$@.raw)""
	@"$(SED)" -e "s/^XLUA_VM_MEMBERS=//" -e "s/ /\n/g" "$@.raw" > "$@"
else
	@printf '%s\n' $(vm_names) > "$@"
endif

# Optional private resources may have spaces or hidden files. Let find and zip
# exchange their names a line at a time, outside Make's whitespace-separated lists.
ifneq ($(strip $(XLUA_LUA_DIR)),)
empty :=
space := $(empty) $(empty)
custom_path = $(subst $(space),\$(space),$(XLUA_LUA_DIR))
ifeq ($(wildcard $(custom_path)/.),)
$(error Missing XLUA_LUA_DIR directory: $(XLUA_LUA_DIR))
endif
clashes := $(foreach f,$(filter .lua/%,$(vm_names)),$(if $(wildcard $(custom_path)/$(patsubst .lua/%,%,$(f))),$(f)))
ifneq ($(strip $(clashes)),)
$(error Duplicate VM resource: $(strip $(clashes)))
endif
custom_list := $(ODIR)/custom.lst
$(vmzip): FORCE
$(custom_list): FORCE | $(ODIR)
	@$(cd_dir) "$(XLUA_LUA_DIR)" && $(call tool,find) . -type f -print > "$(call abs_path,$@.raw)"
ifeq ($(host_os),Windows)
	@"$(SED)" -e "s|\\|/|g" -e "s|^[.]/|.lua/|" "$@.raw" > "$@"
else
	@"$(SED)" -e "s|^[.]/|.lua/|" "$@.raw" > "$@"
endif
endif

$(vmzip): $(vm_list) $(vm_inputs) $(custom_list)
	$(foreach dir,$(vm_dirs),$(call stage_dir,$(dir)))
ifneq ($(strip $(XLUA_LUA_DIR)),)
	@$(call tool,cp) -pfR "$(XLUA_LUA_DIR)/." "$(stage)/.lua"
endif
	@$(call tool,rm) -f "$@.tmp.zip"
	@$(call tool,cat) "$(vm_list)" $(if $(custom_list),"$(custom_list)") > "$@.lst"
	@$(cd_dir) "$(stage)" && "$(ZIP_TOOL)" -q -X -D "$(call abs_path,$@.tmp.zip)" -@ < "$(call abs_path,$@.lst)"
ifneq ($(strip $(XLUA_LUA_DIR)),)
	@$(call replace,$@.tmp.zip,$@)
else
	@$(call tool,mv) -f "$@.tmp.zip" "$@"
endif

# bin2c runs during the build, so compile it for the host even when xlua is cross-compiled.
ifeq ($(strip $(BIN2C)),)
bin2c_src := $(root)/tools/bin2c.c
BIN2C := $(ODIR)/bin2c$(if $(filter Windows,$(host_os)),.exe)
HOSTCC ?= $(if $(filter Windows,$(host_os)),cl,cc)
$(BIN2C): $(bin2c_src) | $(ODIR)
ifeq ($(host_os),Windows)
	$(HOSTCC) /nologo /O2 /Fo"$@.obj" /Fe"$@" "$<"
else
	$(HOSTCC) -O2 -o "$@" "$<"
endif
bin2c_dep := $(BIN2C)
endif

$(ODIR)/vm-data.h: $(vmzip) $(bin2c_dep)
	"$(BIN2C)" -d bytes "$(vmzip)" "$@.tmp"
	@$(call tool,mv) -f "$@.tmp" "$@"
