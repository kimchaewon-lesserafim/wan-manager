/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <stdlib.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>

#include "test_wan_manager_hooks.h"
#include "test_utils.h"

#define MOD_DUMMY_USER "dummy-cb-ctrl"

static uint32_t hook_id = 0;

// Helper function to check if an amxc_var_t variable is set correctly.
// Returns 1 on success, -1 otherwise.
static int var_equal_check(const LargestIntegralType value, const LargestIntegralType check_value_data) {
    amxc_var_t* a = (amxc_var_t*) value;
    amxc_var_t* b = (amxc_var_t*) check_value_data;
    int result = -1;
    int rv = 0;

    if((amxc_var_compare(a, b, &result) != 0) || (result != 0)) {
        print_message("Found unexpected value:\n");
        print_message("<from plugin>\n");
        amxc_var_dump(a, 1);
        print_message("<from unit test>\n");
        amxc_var_dump(b, 1);
        goto exit;
    }

    rv = 1;

exit:
    return rv;
}

static int dummy_hook_cb(UNUSED const char* function_name,
                         UNUSED amxc_var_t* args,
                         UNUSED amxc_var_t* ret) {
    print_message("Check cb data...\n");
    check_expected(args);
    return 0;
}

static int register_dummy_hook_user_functions(void) {
    amxm_shared_object_t* so = amxm_get_so("self");
    amxm_module_t* mod = NULL;
    assert_non_null(so);
    assert_int_equal(amxm_module_register(&mod, so, MOD_DUMMY_USER), 0);
    assert_int_equal(amxm_module_add_function(mod, "hook-cb", dummy_hook_cb), 0);

    return 0;
}

int test_wan_manager_hooks_setup(void** state) {
    test_wan_manager_setup_apply_enabled(state);
    register_dummy_hook_user_functions();
    hook_id = 0;
    return 0;
}

static amxc_var_t* generate_register_hook_data(const char* wan_mode, const char* wan_interface, hooktype_t hook_type,
                                               const char* so_name, const char* module, const char* function) {
    amxc_var_t* data = NULL;

    amxc_var_new(&data);
    amxc_var_set_type(data, AMXC_VAR_ID_HTABLE);

    amxc_var_add_key(cstring_t, data, "wan_mode", wan_mode);
    amxc_var_add_key(cstring_t, data, "wan_interface", wan_interface);
    amxc_var_add_key(uint32_t, data, "hook_type", hook_type);
    amxc_var_add_key(cstring_t, data, "so_name", so_name);
    amxc_var_add_key(cstring_t, data, "module_name", module);
    amxc_var_add_key(cstring_t, data, "function", function);

    return data;
}

static amxc_var_t* generate_cb_data(const char* wan_mode, const char* interface_ref, hooktype_t hook_type, bool enable) {
    amxc_var_t* data = NULL;

    amxc_var_new(&data);
    amxc_var_set_type(data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, data, "wan_mode", wan_mode);
    amxc_var_add_key(cstring_t, data, "interface_ref", interface_ref);
    amxc_var_add_key(uint32_t, data, "hook_type", hook_type);
    amxc_var_add_key(bool, data, "enable", enable);

    return data;
}

static void test_deregister_hook(uint32_t id) {
    amxc_var_t data_unregister;
    amxc_var_t ret;

    amxc_var_init(&data_unregister);
    amxc_var_init(&ret);

    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(&data_unregister, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &data_unregister, "hook_id", id);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "deregister-hook", &data_unregister, &ret), 0);

    amxc_var_clean(&ret);
    amxc_var_clean(&data_unregister);
}

void test_wan_manager_register_deregister_hooks(UNUSED void** state) {
    amxc_var_t* data_register = generate_register_hook_data("demo_pppmode", "wan", 5, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_invalid_hook = generate_register_hook_data("demo_pppmode", "wan", 50000, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_invalid_wanmode = generate_register_hook_data("wan_invalid", "wan", 5, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_enable = generate_cb_data("demo_pppmode", "Device.PPP.Interface.1", 5, true);
    amxc_var_t* cb_data_disable = generate_cb_data("demo_pppmode", "Device.PPP.Interface.1", 5, false);
    amxc_var_t ret;

    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    // Register with a non-existing wanmode should fail
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_invalid_wanmode, &ret), -1);
    // Register with a non-existing hook_type should fail
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_invalid_hook, &ret), -1);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);

    // Calling it twice with same arguments should fail, because the hook does not need to be registered twice
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register, &ret), -1);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable);
    SET_WAN_MODE_VERBOSE("demo_pppmode", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable);
    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    test_deregister_hook(hook_id);
    hook_id++;  // Increase expected hook_id for next test

    // No hooks called since we unregistered before
    SET_WAN_MODE_VERBOSE("demo_pppmode", amxd_status_ok, true);

    amxc_var_delete(&cb_data_disable);
    amxc_var_delete(&cb_data_enable);
    amxc_var_delete(&data_register_invalid_wanmode);
    amxc_var_delete(&data_register_invalid_hook);
    amxc_var_delete(&data_register);
    amxc_var_clean(&ret);
}

void test_wan_manager_dhcp_hooks(UNUSED void** state) {
    amxc_var_t* data_register_pre_dhcpv4 = generate_register_hook_data("demo_wanmode", "wan", 1, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_post_dhcpv6 = generate_register_hook_data("demo_wanmode", "wan", 12, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_post_vlan = generate_register_hook_data("", "", 18, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_pre_phys = generate_register_hook_data("demo_pppmode", "", 7, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_post_phys = generate_register_hook_data("demo_pppmode", "", 17, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_enable_dhcpv4 = generate_cb_data("demo_wanmode", "Device.DHCPv4.Client.1", 1, true);
    amxc_var_t* cb_data_disable_dhcpv4 = generate_cb_data("demo_wanmode", "Device.DHCPv4.Client.1", 1, false);
    amxc_var_t* cb_data_enable_dhcpv6 = generate_cb_data("demo_wanmode", "Device.DHCPv6.Client.1", 12, true);
    amxc_var_t* cb_data_disable_dhcpv6 = generate_cb_data("demo_wanmode", "Device.DHCPv6.Client.1", 12, false);
    amxc_var_t* cb_data_enable_pre_phy = generate_cb_data("demo_pppmode", "Device.XPON.ONU.1.EthernetUNI.1", 7, true);
    amxc_var_t* cb_data_enable_post_phy = generate_cb_data("demo_pppmode", "Device.XPON.ONU.1.EthernetUNI.1", 17, true);
    amxc_var_t* cb_data_disable_pre_phy = generate_cb_data("demo_pppmode", "Device.XPON.ONU.1.EthernetUNI.1", 7, false);
    amxc_var_t* cb_data_disable_post_phy = generate_cb_data("demo_pppmode", "Device.XPON.ONU.1.EthernetUNI.1", 17, false);
    amxc_var_t ret;

    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    // No dummy_hook_cb calls should be made for the POST_VLAN_HOOK
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_post_vlan, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_pre_dhcpv4, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_post_dhcpv6, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_pre_phys, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_post_phys, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_pre_phy);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_post_phy);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_dhcpv4);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_dhcpv6);
    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_dhcpv4);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_dhcpv6);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_pre_phy);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_post_phy);
    SET_WAN_MODE_VERBOSE("demo_pppmode", amxd_status_ok, true);

    test_deregister_hook(hook_id - 1);
    test_deregister_hook(hook_id - 2);
    test_deregister_hook(hook_id - 3);
    test_deregister_hook(hook_id - 4);
    test_deregister_hook(hook_id - 5);

    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    amxc_var_delete(&cb_data_disable_post_phy);
    amxc_var_delete(&cb_data_disable_pre_phy);
    amxc_var_delete(&cb_data_enable_post_phy);
    amxc_var_delete(&cb_data_enable_pre_phy);
    amxc_var_delete(&cb_data_disable_dhcpv6);
    amxc_var_delete(&cb_data_enable_dhcpv6);
    amxc_var_delete(&cb_data_disable_dhcpv4);
    amxc_var_delete(&cb_data_enable_dhcpv4);
    amxc_var_delete(&data_register_post_phys);
    amxc_var_delete(&data_register_pre_phys);
    amxc_var_delete(&data_register_post_vlan);
    amxc_var_delete(&data_register_post_dhcpv6);
    amxc_var_delete(&data_register_pre_dhcpv4);
    amxc_var_clean(&ret);
}

void test_wan_manager_ppp6_hooks(UNUSED void** state) {
    amxc_var_t* data_register_post_ppp = generate_register_hook_data("demo_ppp6mode", "wan", 16, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_post_dslite = generate_register_hook_data("demo_ppp6mode", "wan", 19, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_enable_ppp = generate_cb_data("demo_ppp6mode", "Device.PPP.Interface.1", 16, true);
    amxc_var_t* cb_data_disable_ppp = generate_cb_data("demo_ppp6mode", "Device.PPP.Interface.1", 16, false);
    amxc_var_t* cb_data_enable_dslite = generate_cb_data("demo_ppp6mode", "Device.DSLite.InterfaceSetting.1", 19, true);
    amxc_var_t* cb_data_disable_dslite = generate_cb_data("demo_ppp6mode", "Device.DSLite.InterfaceSetting.1", 19, false);
    amxc_var_t ret;

    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_post_ppp, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_post_dslite, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id);
    hook_id++;

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_ppp);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_dslite);
    SET_WAN_MODE_VERBOSE("demo_ppp6mode", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_dslite);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_ppp);
    SET_WAN_MODE_VERBOSE("demo_pppmode", amxd_status_ok, true);

    test_deregister_hook(hook_id - 1);
    test_deregister_hook(hook_id - 2);

    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    amxc_var_delete(&cb_data_disable_dslite);
    amxc_var_delete(&cb_data_enable_dslite);
    amxc_var_delete(&cb_data_disable_ppp);
    amxc_var_delete(&cb_data_enable_ppp);
    amxc_var_delete(&data_register_post_dslite);
    amxc_var_delete(&data_register_post_ppp);
    amxc_var_clean(&ret);
}

void test_wan_manager_empty_wanmode_hooks(UNUSED void** state) {
    amxc_var_t* data_register_ipv4 = generate_register_hook_data("", "wan", 3, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_register_ipv6 = generate_register_hook_data("", "wan", 4, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_ipv4_enable = generate_cb_data("demo_wanmode", "Device.IP.Interface.2", 3, true);
    amxc_var_t* cb_data_ipv4_disable = generate_cb_data("demo_wanmode", "Device.IP.Interface.2", 3, false);
    amxc_var_t* cb_data_ipv6_enable = generate_cb_data("demo_wanmode", "Device.IP.Interface.2", 4, true);
    amxc_var_t* cb_data_ipv6_disable = generate_cb_data("demo_wanmode", "Device.IP.Interface.2", 4, false);
    amxc_var_t* cb_data_ipv4_ppp_enable = generate_cb_data("demo_pppmode", "Device.IP.Interface.2", 3, true);
    amxc_var_t* cb_data_ipv4_ppp_disable = generate_cb_data("demo_pppmode", "Device.IP.Interface.2", 3, false);
    amxc_var_t* cb_data_ipv6_ppp_enable = generate_cb_data("demo_pppmode", "Device.IP.Interface.6", 4, true);
    amxc_var_t* cb_data_ipv6_ppp_disable = generate_cb_data("demo_pppmode", "Device.IP.Interface.6", 4, false);
    amxc_var_t ret;

    amxc_var_init(&ret);

    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_ipv4, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id++);
    amxc_var_clean(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register_ipv6, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id++);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv4_disable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv6_disable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv4_ppp_enable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv6_ppp_enable);
    SET_WAN_MODE_VERBOSE("demo_pppmode", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv4_ppp_disable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv6_ppp_disable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv4_enable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_ipv6_enable);
    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);


    test_deregister_hook(hook_id - 1);
    test_deregister_hook(hook_id - 2);

    amxc_var_delete(&cb_data_ipv6_ppp_disable);
    amxc_var_delete(&cb_data_ipv6_ppp_enable);
    amxc_var_delete(&cb_data_ipv4_ppp_disable);
    amxc_var_delete(&cb_data_ipv4_ppp_enable);
    amxc_var_delete(&cb_data_ipv6_disable);
    amxc_var_delete(&cb_data_ipv6_enable);
    amxc_var_delete(&cb_data_ipv4_disable);
    amxc_var_delete(&cb_data_ipv4_enable);
    amxc_var_delete(&data_register_ipv6);
    amxc_var_delete(&data_register_ipv4);
    amxc_var_clean(&ret);
}

void test_wan_manager_empty_wanmodeintf_hooks(UNUSED void** state) {
    amxc_var_t* data_register = generate_register_hook_data("demo_link", "", 0, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_enable_wan = generate_cb_data("demo_link", "Device.Logical.Interface.1", 0, true);
    amxc_var_t* cb_data_enable_voip = generate_cb_data("demo_link", "Device.Logical.Interface.5", 0, true);
    amxc_var_t* cb_data_enable_mgmt = generate_cb_data("demo_link", "Device.Logical.Interface.6", 0, true);
    amxc_var_t* cb_data_disable_wan = generate_cb_data("demo_link", "Device.Logical.Interface.1", 0, false);
    amxc_var_t* cb_data_disable_voip = generate_cb_data("demo_link", "Device.Logical.Interface.5", 0, false);
    amxc_var_t* cb_data_disable_mgmt = generate_cb_data("demo_link", "Device.Logical.Interface.6", 0, false);
    amxc_var_t ret;

    amxc_var_init(&ret);

    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_register, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id++);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_wan);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_wan);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_voip);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_voip);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_mgmt);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_enable_mgmt);
    SET_WAN_MODE_VERBOSE("demo_link", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_wan);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_wan);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_voip);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_voip);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_mgmt);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_disable_mgmt);
    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    amxc_var_delete(&cb_data_disable_mgmt);
    amxc_var_delete(&cb_data_disable_voip);
    amxc_var_delete(&cb_data_disable_wan);
    amxc_var_delete(&cb_data_enable_mgmt);
    amxc_var_delete(&cb_data_enable_voip);
    amxc_var_delete(&cb_data_enable_wan);
    amxc_var_delete(&data_register);
    amxc_var_clean(&ret);
}

void test_wan_manager_empty_wanmode_empty_wanmodeintf_hooks(UNUSED void** state) {
    amxc_var_t* data_pre_register = generate_register_hook_data("", "", 8, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* data_post_register = generate_register_hook_data("", "", 18, "self", MOD_DUMMY_USER, "hook-cb");
    amxc_var_t* cb_data_pre_enable = generate_cb_data("demo_vlanmode", "Device.Ethernet.VLANTermination.1.", 8, true);
    amxc_var_t* cb_data_post_enable = generate_cb_data("demo_vlanmode", "Device.Ethernet.VLANTermination.1.", 18, true);
    amxc_var_t* cb_data_pre_disable = generate_cb_data("demo_vlanmode", "Device.Ethernet.VLANTermination.1.", 8, false);
    amxc_var_t* cb_data_pro_disable = generate_cb_data("demo_vlanmode", "Device.Ethernet.VLANTermination.1.", 18, false);
    amxc_var_t ret;

    amxc_var_init(&ret);

    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_pre_register, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id++);
    assert_int_equal(amxm_execute_function("self", "dm-mngr", "register-hook", data_post_register, &ret), 0);
    assert_int_equal(GET_UINT32(&ret, "hook_id"), hook_id++);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_pre_enable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_post_enable);
    SET_WAN_MODE_VERBOSE("demo_vlanmode", amxd_status_ok, true);

    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_pre_disable);
    expect_check(dummy_hook_cb, args, var_equal_check, cb_data_pro_disable);
    SET_WAN_MODE_VERBOSE("demo_wanmode", amxd_status_ok, true);

    amxc_var_delete(&cb_data_pro_disable);
    amxc_var_delete(&cb_data_pre_disable);
    amxc_var_delete(&cb_data_post_enable);
    amxc_var_delete(&cb_data_pre_enable);
    amxc_var_delete(&data_post_register);
    amxc_var_delete(&data_pre_register);
    amxc_var_clean(&ret);
}
