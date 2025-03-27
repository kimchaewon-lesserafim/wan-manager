/**
 * @file test_wan_manager_network_selector.c
 *
 * @brief This file contains implementation of network_selector functionalities and
 *        event handling
 *
 * @copyright Copyright (c) 2024, AT&T Intellectual Property. All other rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted
 * provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions
 *    and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of
 *    conditions and the following disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 * 3. All advertising materials mentioning features or use of this software must display the
 *    following acknowledgement:  This product includes software developed by the AT&T.
 * 4. Neither the name of AT&T nor the names of its contributors may be used to endorse or
 *    promote products derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY AT&T INTELLECTUAL PROPERTY ''AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL AT&T INTELLECTUAL PROPERTY BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;  LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 */

#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>

#include "dm_wan_mode.h"
#include "netmodel/nm_query.h"
#include "test_wan_manager_network_selector.h"
#include "test_utils.h"
#include "reset_mock.h"

#include "network-selector/network_selector.h"

void test_wan_manager_network_selector_start(UNUSED void** state) {
    char* operation_mode = NULL;
    amxd_dm_t* dm = test_get_dm();
    amxd_trans_t transaction;
    amxd_object_t* wan_manager = amxd_dm_findf(test_get_dm(), "WANManager.");

    assert_non_null(wan_manager);

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, wan_manager);
    amxd_trans_set_value(cstring_t, &transaction, "OperationMode", "Automatic");
    amxd_trans_apply(&transaction, dm);

    test_handle_events();

    amxd_trans_clean(&transaction);

    operation_mode = amxd_object_get_cstring_t(wan_manager, "OperationMode", NULL);
    assert_string_equal("Automatic", operation_mode);
    free(operation_mode);

    _update_network_selector(NULL, NULL, NULL);
    assert_int_equal(network_selector_start(), 0);

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, wan_manager);
    amxd_trans_set_value(cstring_t, &transaction, "OperationMode", "Manual");
    amxd_trans_apply(&transaction, dm);

    test_handle_events();

    amxd_trans_clean(&transaction);

    operation_mode = amxd_object_get_cstring_t(wan_manager, "OperationMode", NULL);
    assert_string_equal("Manual", operation_mode);
    free(operation_mode);

    _update_network_selector(NULL, NULL, NULL);
    assert_int_not_equal(network_selector_start(), 0);
}

void test_wan_manager_network_selector_set_wan_mode(UNUSED void** state) {
    amxc_var_t* data = NULL;
    amxc_var_t* ret = NULL;
    amxd_object_t* wanm_obj = get_wan_manager_obj();
    amxd_object_t* intf_obj = amxd_object_findf(wanm_obj, "WAN.test_mode.Intf.1.");
    char* wan_mode = NULL;

    amxc_var_new(&ret);

    wan_mode = amxd_object_get_value(cstring_t, wanm_obj, "WANMode", NULL);
    assert_non_null(wan_mode);
    assert_string_not_equal(wan_mode, "test_mode");
    free(wan_mode);

    amxc_var_delete(&data);
    data = read_json_from_file("test_data/test_mode.json");
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "set-wan-mode", data, ret), 0);

    wan_mode = amxd_object_get_value(cstring_t, wanm_obj, "WANMode", NULL);
    assert_non_null(wan_mode);
    assert_string_equal(wan_mode, "test_mode");
    free(wan_mode);

    assert_non_null(intf_obj);
    assert_non_null(intf_obj->priv);

    amxc_var_delete(&data);
    amxc_var_delete(&ret);
}
