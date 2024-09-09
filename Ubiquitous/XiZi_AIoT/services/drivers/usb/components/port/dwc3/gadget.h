#ifndef GADGET_H_
#define GADGET_H_

#include <strings.h>
#include <stdint.h>
#include "usbh_core.h"

struct usb_gadget {
    int speed;
    int max_speed;
    int state;
    uint8_t is_dualspeed:1;
    uint8_t is_otg:1;
    uint8_t is_a_peripheral:1;
    uint8_t b_hnp_enable:1;
    uint8_t a_hnp_support:1;
    uint8_t a_alt_hnp_support:1;
    uint8_t quirk_ep_out_aligned_size:1;
    const char *name;
    void *dev;
};






#endif
