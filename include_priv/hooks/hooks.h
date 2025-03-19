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
#ifndef __HOOKS_H__
#define __HOOKS_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "wan_hook_types.h"

#include <stdbool.h>
#include <stdint.h>

#include <amxc/amxc.h>

/**
 * A WANMode is changed (enabled or disabled) step by step in different layers (logical,ip,dhcp,ppp,...).
 * For each layer a PRE and POST hook is defined that can be used by a module to act on a change of a specific layer.
 * This is done by calling a callback function of the module that registered this hook with the following information:
 *  - hook_type (cstring_t):     Hook type as defined in hooks.h
 *  - wan_mode (cstring_t):      The WANMode that is changed
 *  - interface_ref (cstring_t): The InterfaceRef as defined in the WANManager Data model:
 *                                - For PRE_LOGICAL_HOOK/POST_LOGICAL_HOOK: "Device.Logical.i"
 *                                - For PRE_DHCP(v4|v6)_HOOK/POST_DHCP(v4|v6)_HOOK: Either "Device.DHCPv4.Client.i" or Device.DHCPv6.Client.i"
 *                                - For PRE_PPP(v4|v6)_HOOK, POST_PPP(v4|v6)_HOOK: "Device.PPP.Interface.i"
 *                                - For PRE_IP(v4|v6)_HOOK, POST_IP(v4|v6)_HOOK: "Device.IP.Interface.i"
 *                                - For PRE_PHYS_HOOK, POST_PHYS_HOOK: "Device.Ethernet.Interface.i", "Device.Cellular.Interface.i", "Device.GPON..."
 *                                - For PRE_VLAN_HOOK, POST_VLAN_HOOK: "Device.Ethernet.VLANTermination.i"
 *  - enable (bool):             The Interface layer is going to be enabled or disabled. The linking of the Interface (LowerLayer Parameter) can be changed
 *
 * Examples on how to use this can be found in the unit tests (directory "${WANMANAGER_DIR}/test/wan_manager_hooks/").
 */

/* The list of defined hook_types can be found in wan_hook_types.h */

/**
 * amxm function that can be called from within a module to hook into a specific pre or post hook.
 * The function is added to the wan-manager with name "register-hook".
 *
 * This function requires that:
 * - Parameter "args" is initialized and contains a hash table with following keys:
 *    - wan_mode (cstring_t):      Alias of the WANMode, if none is specified the callback function is called for all WANModes.
 *    - wan_interface (cstring_t): Alias of the WANIntf in a WANMode, if none is specified the callback function is called  for all WANIntf (wan, voip, iptv, mgmt).
 *    - hook_type (cstring_t):     Hook type as defined in hooks.h
 *    - module (cstring_t):        Name of the module that calls the register_hook function
 *    - function (cstring_t):      Function in the calling module that is used as callback function when a hook is executed
 * - Argument ret is initialized
 *
 * This function returns 0 on success, -1 otherwise
 *
 * Output parameter "ret" will contain a hash table with following keys:
 * - hook_id (uint32_t): Id of the newly created hook.
 */
int register_hook(const char* function_name, amxc_var_t* args, amxc_var_t* ret);

/**
 * amxm function that can be called from within a module to deregister a previously assigned hook.
 * The function is added to the wan-manager with name "deregister-hook".
 *
 * This function requires that:
 * - Parameter "args" is initialized and contains a hash table with following keys:
 *    - hook_id (uint32_t):        ID of a hook that was previously assigned by "register-hook"
 *
 * This function returns 0 on success, -1 otherwise
 */
int deregister_hook(const char* function_name, amxc_var_t* args, amxc_var_t* ret);


/* INTERNAL FUNCTIONS*/
int hooks_init(void);
int hooks_cleanup(void);

void execute_callbacks_for(hooktype_t hook_type, bool enable, const char* wan_mode_name, const char* wan_mode_intf_name);

#ifdef __cplusplus
}
#endif

#endif // __HOOKS_H__
