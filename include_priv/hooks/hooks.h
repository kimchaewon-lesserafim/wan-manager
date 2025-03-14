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
