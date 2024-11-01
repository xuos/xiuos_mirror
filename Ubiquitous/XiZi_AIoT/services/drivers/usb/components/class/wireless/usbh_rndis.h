/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */


/*************************************************
File name: usbh_rndis.h
Description: adopt cherry USB to XiZi AIOT.
Others: take CherryUSB v0.10.2/class/wireless/usbh_rndis.h for references
        https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/class/wireless/usbh_rndis.h

History: 
1. Date: 2024-07-09
Author: AIIT XUOS Lab
Modification: Add usb_def.h stdbool.h and usb_hc.h because of a compilation error.
*************************************************/
#ifndef USBH_RNDIS_H_
#define USBH_RNDIS_H_

#include <stdbool.h>
#include "usb_def.h"
#include "usb_cdc.h"
#include "usb_hc.h"

struct usbh_rndis {
    struct usbh_hubport *hport;

    uint8_t ctrl_intf; /* Control interface number */
    uint8_t data_intf; /* Data interface number */
    uint8_t minor;
    usbh_pipe_t bulkin;          /* Bulk IN endpoint */
    usbh_pipe_t bulkout;         /* Bulk OUT endpoint */
    usbh_pipe_t intin;           /* Notify endpoint */
    struct usbh_urb bulkin_urb;  /* Bulk IN urb */
    struct usbh_urb bulkout_urb; /* Bulk OUT urb */
    uint32_t request_id;

    uint32_t ep_mps;
    uint32_t link_speed;
    bool link_status;
    uint8_t mac[6];
};

#ifdef __cplusplus
extern "C" {
#endif
int usbh_rndis_initialize(struct usbh_bus *usb);

int usbh_rndis_bulk_out_transfer(struct usbh_rndis *rndis_class, uint8_t *buffer, uint32_t buflen, uint32_t timeout);
int usbh_rndis_bulk_in_transfer(struct usbh_rndis *rndis_class, uint8_t *buffer, uint32_t buflen, uint32_t timeout);

int usbh_rndis_keepalive(struct usbh_rndis *rndis_class);
int usbh_rndis_query_msg_transfer(struct usbh_rndis *rndis_class, uint32_t oid, uint32_t query_len, uint8_t *info, uint32_t *info_len);

void usbh_rndis_run(struct usbh_rndis *rndis_class);
void usbh_rndis_stop(struct usbh_rndis *rndis_class);

#ifdef __cplusplus
}
#endif

#endif /* USBH_RNDIS_H_ */
