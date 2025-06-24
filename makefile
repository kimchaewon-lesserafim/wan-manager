-include $(CONFIGDIR)/components.config

export INSTALL ?= install
export PKG_CONFIG_LIBDIR ?= /usr/lib/pkgconfig
export BINDIR ?= /usr/bin
export LIBDIR ?= /usr/lib
export SLIBDIR ?= /usr/lib
export LUALIBDIR ?= /usr/lib/lua
export INCLUDEDIR ?= /usr/include
export INITDIR ?= /etc/init.d
export ACLDIR ?= /etc/acl
export DOCDIR ?= $(D)/usr/share/doc/wan-manager
export PROCMONDIR ?= /usr/lib/processmonitor/scripts
export RESETDIR ?= /etc/reset
export MACHINE ?= $(shell $(CC) -dumpmachine)

export COMPONENT = wan-manager

compile:
	$(MAKE) -C src all
	$(MAKE) -C odl all

clean:
	$(MAKE) -C src clean
	$(MAKE) -C odl clean
	$(MAKE) -C test clean

install:
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_caps.odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT)_caps.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_events.odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT)_events.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_WAN_definition.odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT)_WAN_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_WAN_Intf_definition.odl $(D)/etc/amx/$(COMPONENT)/$(COMPONENT)_WAN_Intf_definition.odl
	$(INSTALL) -d -m 0755 $(D)//etc/amx/$(COMPONENT)/defaults.d
	$(INSTALL) -D -p -m 0644 odl/defaults.d/* $(D)/etc/amx/$(COMPONENT)/defaults.d/
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(D)/etc/amx/tr181-device/extensions/01_device-x_prpl-com_wanmanager_mapping.odl
	$(INSTALL) -D -p -m 0660 acl/admin/$(COMPONENT).json $(D)$(ACLDIR)/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/cwmp/$(COMPONENT).json $(D)$(ACLDIR)/cwmp/$(COMPONENT).json
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/$(COMPONENT).so $(D)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -d -m 0755 $(D)/$(INCLUDEDIR)
	$(INSTALL) -D -p -m 0644 include/*.h $(D)$(INCLUDEDIR)/
	$(INSTALL) -d $(D)$(BINDIR)
	ln -sfr $(D)$(BINDIR)/amxrt $(D)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(D)$(INITDIR)/$(COMPONENT)
	$(INSTALL) -d $(D)$(LIBDIR)/debuginfo/
	ln -sfr $(D)/$(INITDIR)/$(COMPONENT) $(D)$(LIBDIR)/debuginfo/D$(CONFIG_SAH_AMX_WAN_MANAGER_START_ORDER)$(COMPONENT)

.PHONY: compile clean install


