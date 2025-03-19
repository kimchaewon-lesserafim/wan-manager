/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include "hooks/hooks.h"
#include "ethernet/ethernet.h"
#include "netmodel/nm_query.h"
#include "dm_wan_mode.h"

#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <string.h>

#define ME "hooks"

typedef struct {
    amxc_llist_it_t it;
    char* wan_mode;
    char* wan_interface;
    uint32_t id;
    hooktype_t hook_type;
    // amxm module + function
    char* shared_object_name;
    char* module_name;
    char* callback_function;
} hook_t;

static amxc_llist_t* hooks_list = NULL;

static bool is_equal(hooktype_t h1, hooktype_t h2) {
    return h1 == h2;
}

static bool is_physical_hook_type(hooktype_t h) {
    return is_equal(h, PRE_PHYS_HOOK) || is_equal(h, POST_PHYS_HOOK);
}

static char* get_interface_ref(hooktype_t hook_type, amxd_object_t* wan_mode, amxd_object_t* wan_mode_intf_obj) {
    char* result_str = NULL;
    const char* buffer = NULL;
    amxc_var_t intf_params;

    amxc_var_init(&intf_params);

    when_null(wan_mode, exit);

    if(is_physical_hook_type(hook_type)) {
        buffer = get_physical_reference(wan_mode);
        goto skip_other_hooks;
    }

    amxc_var_set_type(&intf_params, AMXC_VAR_ID_HTABLE);
    amxd_object_get_params(wan_mode_intf_obj, &intf_params, amxd_dm_access_protected);

    if(is_equal(hook_type, PRE_LOGICAL_HOOK) || is_equal(hook_type, POST_LOGICAL_HOOK)) {
        result_str = create_logical_path(GET_CHAR(&intf_params, "Name"));
    } else if(is_equal(hook_type, PRE_DHCPv4_HOOK) || is_equal(hook_type, POST_DHCPv4_HOOK)) {
        buffer = GET_CHAR(&intf_params, DHCPV4_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_DHCPv6_HOOK) || is_equal(hook_type, POST_DHCPv6_HOOK)) {
        buffer = GET_CHAR(&intf_params, DHCPV6_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_IPv4_HOOK) || is_equal(hook_type, POST_IPv4_HOOK)) {
        buffer = GET_CHAR(&intf_params, IPV4_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_IPv6_HOOK) || is_equal(hook_type, POST_IPv6_HOOK)) {
        buffer = GET_CHAR(&intf_params, IPV6_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_PPPv4_HOOK) || is_equal(hook_type, POST_PPPv4_HOOK)) {
        buffer = GET_CHAR(&intf_params, PPPV4_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_PPPv6_HOOK) || is_equal(hook_type, POST_PPPv6_HOOK)) {
        buffer = GET_CHAR(&intf_params, PPPV6_REFERENCE_PATH);
    } else if(is_equal(hook_type, PRE_VLAN_HOOK) || is_equal(hook_type, POST_VLAN_HOOK)) {
        amxc_string_t vlan_path_str;
        nm_query_ll_info_t* info = (nm_query_ll_info_t*) wan_mode->priv;
        char* temp = get_vlan_path(GET_UINT32(&intf_params, "VlanID"), info->lower_layer);

        amxc_string_init(&vlan_path_str, 0);

        when_null(temp, exit);
        amxc_string_setf(&vlan_path_str, DEVICE_PATH "%s", temp);

        result_str = amxc_string_take_buffer(&vlan_path_str);
        amxc_string_clean(&vlan_path_str);
        free(temp);
    } else if(is_equal(hook_type, PRE_DSLITE_HOOK) || is_equal(hook_type, POST_DSLITE_HOOK)) {
        buffer = GET_CHAR(&intf_params, DSLITE_REFERENCE_PATH);
    }

skip_other_hooks:
    if(!str_empty(buffer)) {
        result_str = strdup(buffer);
    }

exit:
    amxc_var_clean(&intf_params);
    return result_str;
}

static hook_t* hook_list_find(hooktype_t hook_type, const char* wan_mode, const char* wan_interface) {
    hook_t* ret_ptr = NULL;
    amxc_llist_for_each(it, hooks_list) {
        hook_t* hook = amxc_container_of(it, hook_t, it);
        if((is_equal(hook_type, hook->hook_type)) && (strcmp(wan_mode, hook->wan_mode) == 0) && (strcmp(wan_interface, hook->wan_interface) == 0)) {
            ret_ptr = hook;
            break;
        }
    }
    return ret_ptr;
}

static void hook_list_delete_item(amxc_llist_it_t* it) {
    hook_t* entry = amxc_container_of(it, hook_t, it);
    amxc_llist_it_take(it);

    free(entry->wan_mode);
    free(entry->wan_interface);
    free(entry->shared_object_name);
    free(entry->module_name);
    free(entry->callback_function);
    free(entry);
    entry = NULL;
}

static void hook_list_delete_all(void) {
    amxc_llist_delete(&hooks_list, hook_list_delete_item);
    hooks_list = NULL;
}

int register_hook(UNUSED const char* function_name,
                  amxc_var_t* args,
                  amxc_var_t* ret) {
    int rv = -1;
    static uint32_t id = 0;
    hook_t* h = NULL;
    const char* wan_mode = GET_CHAR(args, "wan_mode");
    const char* wan_interface = GET_CHAR(args, "wan_interface");
    uint32_t hook_type = GET_UINT32(args, "hook_type");
    const char* so_name = GET_CHAR(args, "so_name");
    const char* module = GET_CHAR(args, "module_name");
    const char* function = GET_CHAR(args, "function");

    when_null_trace(hooks_list, exit, ERROR, "Hooks list not allocated yet.");
    when_false_trace(hook_list_find(hook_type, wan_mode, wan_interface) == NULL, exit, ERROR, "There is already a hook struct in the list");
    when_true_trace(amxc_var_is_null(ret), exit, ERROR, "ret invalid");

    when_null_trace(wan_mode, exit, ERROR, "wan_mode invalid");           // wan_mode can be empty
    when_true_trace(!str_empty(wan_mode) && get_wan_mode(wan_mode) == NULL, exit, ERROR, "Unknown wanmode '%s' provided", wan_mode);
    when_null_trace(wan_interface, exit, ERROR, "wan_interface invalid"); // wan_interface can be empty
    when_true_trace(hook_type > HOOKTYPE_LAST, exit, ERROR, "hook_type invalid");
    when_str_empty_trace(so_name, exit, ERROR, "so_name invalid");
    when_str_empty_trace(module, exit, ERROR, "module invalid");
    when_str_empty_trace(function, exit, ERROR, "function invalid");

    h = (hook_t*) calloc(1, sizeof(hook_t));
    when_null_trace(h, exit, ERROR, "Out of memory");

    h->wan_mode = strdup(wan_mode);
    h->wan_interface = strdup(wan_interface);
    h->id = id++;
    h->hook_type = (hooktype_t) hook_type;
    h->shared_object_name = strdup(so_name);
    h->module_name = strdup(module);
    h->callback_function = strdup(function);
    amxc_llist_append(hooks_list, &(h->it));

    rv = 0;
    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, ret, "hook_id", h->id);

exit:
    return rv;
}

int deregister_hook(UNUSED const char* function_name, amxc_var_t* args, UNUSED amxc_var_t* ret) {
    int rv = -1;
    uint32_t hook_id = GET_UINT32(args, "hook_id");

    amxc_llist_for_each(it, hooks_list) {
        hook_t* hook = amxc_container_of(it, hook_t, it);
        if(hook_id == hook->id) {
            hook_list_delete_item(it);
            rv = 0;
            break;
        }
    }
    when_failed_trace(rv, exit, ERROR, "Failed to deregister hook with id %d", hook_id);

exit:
    return rv;
}

static int execute_callback(hook_t* hook, const char* wan_mode, char* interface_ref, bool enable) {
    amxc_var_t data;
    amxc_var_t ret;
    int rv = -1;

    amxc_var_init(&data);
    amxc_var_init(&ret);

    when_null_trace(hook, exit, ERROR, "Unknown hook");
    when_str_empty_trace(wan_mode, exit, ERROR, "Empty wan_mode found");
    when_str_empty_trace(interface_ref, exit, ERROR, "Empty interface_ref found");

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "wan_mode", wan_mode);
    amxc_var_add_key(cstring_t, &data, "interface_ref", interface_ref);
    amxc_var_add_key(uint32_t, &data, "hook_type", (uint32_t) hook->hook_type);
    amxc_var_add_key(bool, &data, "enable", enable);

    rv = amxm_execute_function(hook->shared_object_name, hook->module_name, hook->callback_function, &data, &ret);

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return rv;
}

void execute_callbacks_for(hooktype_t hook_type, bool enable, const char* wan_mode_name, const char* wan_mode_intf_name) {
    when_str_empty(wan_mode_name, exit);

    amxc_llist_for_each(it, hooks_list) {
        hook_t* hook = amxc_container_of(it, hook_t, it);
        when_null(hook, exit);
        if((is_equal(hook_type, hook->hook_type)) && (str_empty(hook->wan_mode) || (strcmp(hook->wan_mode, wan_mode_name) == 0))) {
            amxd_object_t* wan_mode_obj = get_wan_mode(wan_mode_name);
            when_null_trace(wan_mode_obj, exit, ERROR, "Unknown wanmode %s", wan_mode_name);

            if(str_empty(hook->wan_interface) ||
               (str_empty(wan_mode_intf_name) && is_physical_hook_type(hook_type)) || // Physical interface change is applicable for all interfaces
               (strcmp(hook->wan_interface, wan_mode_intf_name) == 0)) {
                amxd_object_t* wan_mode_intf_obj = amxd_object_findf(wan_mode_obj, ".Intf.[Alias == '%s'].", wan_mode_intf_name);
                char* intf_ref = get_interface_ref(hook_type, wan_mode_obj, wan_mode_intf_obj);
                execute_callback(hook, wan_mode_name, intf_ref, enable);
                free(intf_ref);
            }
        }
    }

exit:
    return;
}

int hooks_init(void) {
    if(hooks_list == NULL) {
        amxc_llist_new(&hooks_list);
    }

    return 0;
}

int hooks_cleanup(void) {
    hook_list_delete_all();

    return 0;
}
