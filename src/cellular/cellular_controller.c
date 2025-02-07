
#include <string.h>
#include <stdlib.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxc/amxc_macros.h>

#include "ctrl/mode_ctrl.h"
#include "cellular/cellular.h"
#include "component.h"
#include "dm_wan_mode.h"

#define ME "cellular-ctrl"

static amxd_status_t cellular_enable(UNUSED mode_ctrl_t mode,
                                     amxc_var_t* const parameters) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t rc = amxd_status_unknown_error;
    const char* cellular_path = NULL;
    const char* wan_mode_str = GET_CHAR(parameters, "wanmode_name");
    amxd_object_t* wan_mode = get_wan_mode(wan_mode_str);

    when_null_trace(wan_mode, exit, ERROR, "Failed to get WANMode");
    cellular_path = object_const_string(wan_mode, "PhysicalReference");
    when_str_empty_trace(cellular_path, exit, ERROR, "Failed to get Cellular interface path");

    // Enable Cellular Interface
    rc = component_set_enable(cellular_path, cellular_get_context(), true);
    when_failed_trace(rc, exit, ERROR, "Failed to enable Cellular interface");

exit:
    SAH_TRACEZ_OUT(ME);
    return rc;
}

static amxd_status_t cellular_disable(UNUSED mode_ctrl_t mode,
                                      amxc_var_t* const parameters) {
    SAH_TRACEZ_IN(ME);
    amxd_status_t rc = amxd_status_unknown_error;
    const char* cellular_path = NULL;
    const char* wan_mode_str = GET_CHAR(parameters, "wanmode_name");
    amxd_object_t* wan_mode = get_wan_mode(wan_mode_str);

    when_null_trace(wan_mode, exit, ERROR, "Failed to get WANMode");
    cellular_path = object_const_string(wan_mode, "PhysicalReference");
    when_str_empty_trace(cellular_path, exit, ERROR, "Failed to get Cellular interface path");

    // Disable Cellular Interface
    rc = component_set_enable(cellular_path, cellular_get_context(), false);
    when_failed_trace(rc, exit, ERROR, "Failed to disable Cellular interface");

exit:
    SAH_TRACEZ_OUT(ME);
    return rc;
}

amxd_status_t cellular_layer(mode_ctrl_t mode,
                             amxc_var_t* const parameters,
                             bool enable) {
    amxd_status_t rc = amxd_status_unknown_error;
    if(enable) {
        rc = cellular_enable(mode, parameters);
    } else {
        rc = cellular_disable(mode, parameters);
    }

    return rc;
}
