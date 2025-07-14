/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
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
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>
#include <amxc/amxc_macros.h>

#include "mock_netmodel.h"
#include "test_wan_manager_startup.h"
#include "dm_wan-manager.h"
#include "dm_wan_mode.h"
#include "test_utils.h"
#include "mock_netmodel.h"

static void test_wan_manager_set_operation_mode(const char* mode) {
    amxd_dm_t* dm = test_get_dm();
    amxd_trans_t transaction;
    amxd_object_t* wan_manager = amxd_dm_findf(test_get_dm(), "WANManager");

    assert_non_null(wan_manager);

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, wan_manager);
    amxd_trans_set_value(cstring_t, &transaction, "OperationMode", mode);
    amxd_trans_apply(&transaction, dm);

    test_handle_events();

    amxd_trans_clean(&transaction);
}

void test_wan_manager_change_wan_mode_intf_type(UNUSED void** state) {
    amxd_object_t* cellular_wan_mode = amxd_dm_findf(test_get_dm(), "WANManager.WAN.demo_cellular.Intf.1");
    amxd_object_t* ethernet_wan_mode = amxd_dm_findf(test_get_dm(), "WANManager.WAN.demo_wanmode.Intf.1");
    char* eth_type = amxd_object_get_value(cstring_t, ethernet_wan_mode, "Type", NULL);
    char* cel_type = amxd_object_get_value(cstring_t, cellular_wan_mode, "Type", NULL);
    amxd_trans_t transaction;

    assert_non_null(cellular_wan_mode);
    assert_non_null(ethernet_wan_mode);

    assert_non_null(eth_type);
    assert_non_null(cel_type);
    assert_string_equal(eth_type, "untagged");
    assert_string_equal(cel_type, "untagged");
    free(eth_type);
    free(cel_type);

    /* Slice can be set as demo_cellular.Intf.1.Type since PhysicalReference is a Cellular one */
    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, cellular_wan_mode);
    amxd_trans_set_value(cstring_t, &transaction, "Type", "slice");
    assert_int_equal(amxd_trans_apply(&transaction, test_get_dm()), 0);
    amxd_trans_clean(&transaction);
    test_handle_events();

    /* Slice cannot be set as demo_wanmode.Intf.1.Type since PhysicalReference is a Ethernet one */
    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, ethernet_wan_mode);
    amxd_trans_set_value(cstring_t, &transaction, "Type", "slice");
    assert_int_equal(amxd_trans_apply(&transaction, test_get_dm()), 10);
    amxd_trans_clean(&transaction);
    test_handle_events();

    /* Set demo_cellular.Intf.1.Type back to untagged */
    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, cellular_wan_mode);
    amxd_trans_set_value(cstring_t, &transaction, "Type", "untagged");
    assert_int_equal(amxd_trans_apply(&transaction, test_get_dm()), 0);
    amxd_trans_clean(&transaction);
    test_handle_events();
}

void test_wan_manager_change_wan_mode_physical_type(UNUSED void** state) {
    amxd_object_t* wan_mode = amxd_dm_findf(test_get_dm(), "WANManager.WAN.demo_SFP");
    char* intf = amxd_object_get_value(cstring_t, wan_mode, "PhysicalType", NULL);
    amxd_trans_t transaction;

    assert_non_null(wan_mode);

    assert_non_null(intf);
    assert_string_equal(intf, "SFP");
    free(intf);

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, wan_mode);
    amxd_trans_set_value(cstring_t, &transaction, "PhysicalType", "Ethernet");
    amxd_trans_apply(&transaction, test_get_dm());

    NM_OPEN_QUERY_GET_INTFS_VERBOSE("eth_intf && upstream");
    NM_OPEN_QUERY_GET_FIRST_PARAM_VERBOSE("NetModel.Intf.ethIntf-ETH0");
    test_handle_events();

    intf = amxd_object_get_value(cstring_t, wan_mode, "PhysicalType", NULL);
    assert_string_equal(intf, "Ethernet");
    free(intf);

    amxd_trans_clean(&transaction);
}

void test_wan_manager_automatic_mode_enable_autosensing_module(UNUSED void** state) {
    amxd_object_t* wan_manager = amxd_dm_findf(test_get_dm(), "WANManager");
    char* operation_mode = NULL;

    assert_non_null(wan_manager);

    operation_mode = amxd_object_get_cstring_t(wan_manager, "OperationMode", NULL);
    assert_string_equal("Manual", operation_mode);
    free(operation_mode);

    test_wan_manager_set_operation_mode("Automatic");
    operation_mode = amxd_object_get_cstring_t(wan_manager, "OperationMode", NULL);
    assert_string_equal("Automatic", operation_mode);
    free(operation_mode);

    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_wanmode
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_vlanmode
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // test_mode
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_pppmode
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_ppp6mode
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_dslite
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_link
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_cellular
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_cellular_v4v6
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_cellular_v6
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_cellular_slices
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_SFP (info->upstream_intf_path is filled in the meantime so there is a call for this wanmode)
    NM_OPEN_QUERY_ISUP_VERBOSE(""); // demo_test
    test_wan_manager_set_operation_mode("Manual");
    operation_mode = amxd_object_get_cstring_t(wan_manager, "OperationMode", NULL);
    assert_string_equal("Manual", operation_mode);
    free(operation_mode);
}

static void reset_apply_at_next_boot(amxd_object_t* wanm_obj) {
    amxd_trans_t trans;
    amxd_trans_init(&trans);

    amxd_trans_select_object(&trans, wanm_obj);
    amxd_trans_set_value(bool, &trans, "ApplyAtNextBoot", true);
    amxd_trans_apply(&trans, wan_get_dm());

    amxd_trans_clean(&trans);
}

void test_apply_at_next_boot(UNUSED void** state) {
    const char* current_wanmodes = get_current_wan_mode_str();
    amxc_string_t current_wan_modes_str;
    amxc_llist_t current_list;
    amxd_object_t* wanm_obj = amxd_dm_findf(wan_get_dm(), "WANManager");
    bool apply = amxd_object_get_value(bool, wanm_obj, "ApplyAtNextBoot", NULL);

    amxc_string_init(&current_wan_modes_str, 0);
    amxc_llist_init(&current_list);

    assert_false(apply);
    assert_non_null(current_wanmodes);

    amxc_string_set(&current_wan_modes_str, current_wanmodes);
    amxc_string_split_to_llist(&current_wan_modes_str, &current_list, ',');
    amxc_llist_for_each(it, &current_list) {
        physical_type_t physical_type = physical_type_last;
        const char* wan_mode = amxc_string_get(amxc_string_from_llist_it(it), 0);
        amxd_object_t* wan_mode_obj = get_wan_mode(wan_mode);

        assert_non_null(wan_mode_obj);

        reset_apply_at_next_boot(wanm_obj);
        apply = amxd_object_get_value(bool, wanm_obj, "ApplyAtNextBoot", NULL);
        assert_true(apply);

        physical_type = get_physical_type(wan_mode_obj);
        assert_false(physical_type == physical_type_last);

        expect_netmodel_openQuery_isUp("ipv4-up", __FILE__, __LINE__); // Enables demo_wanmode
        expect_netmodel_openQuery_isUp("ipv6-up", __FILE__, __LINE__);
        wan_manager_found_ll(physical_type);

        apply = amxd_object_get_value(bool, wanm_obj, "ApplyAtNextBoot", NULL);
        assert_false(apply);
    }

    amxc_llist_clean(&current_list, amxc_string_list_it_free);
    amxc_string_clean(&current_wan_modes_str);
}
