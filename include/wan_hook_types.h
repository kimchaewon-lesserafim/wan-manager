#ifndef __WAN_HOOK_TYPES_H__
#define __WAN_HOOK_TYPES_H__

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum  {
    /* Hooks called before associated layer is changed */
    PRE_LOGICAL_HOOK = 0,
    PRE_DHCPv4_HOOK,
    PRE_DHCPv6_HOOK,
    PRE_IPv4_HOOK,
    PRE_IPv6_HOOK,
    PRE_PPPv4_HOOK,
    PRE_PPPv6_HOOK,
    PRE_PHYS_HOOK,
    PRE_VLAN_HOOK,
    PRE_DSLITE_HOOK,
    /* Hooks called after associated layer is changed */
    POST_LOGICAL_HOOK,
    POST_DHCPv4_HOOK,
    POST_DHCPv6_HOOK,
    POST_IPv4_HOOK,
    POST_IPv6_HOOK,
    POST_PPPv4_HOOK,
    POST_PPPv6_HOOK,
    POST_PHYS_HOOK,
    POST_VLAN_HOOK,
    POST_DSLITE_HOOK,
} hooktype_t;

#define HOOKTYPE_LAST POST_DSLITE_HOOK

#ifdef __cplusplus
}
#endif

#endif // __WAN_HOOK_TYPES_H__
