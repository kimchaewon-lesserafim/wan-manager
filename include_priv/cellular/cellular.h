#ifndef __CELLULAR_H__
#define __CELLULAR_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>

amxd_status_t cellular_layer(mode_ctrl_t mode,
                             amxc_var_t* const parameters,
                             bool enable);

#ifdef __cplusplus
}
#endif

#endif // __CELLULAR_H__
