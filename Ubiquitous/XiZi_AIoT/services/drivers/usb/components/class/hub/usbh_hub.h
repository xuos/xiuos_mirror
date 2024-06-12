/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef USBH_HUB_H_
#define USBH_HUB_H_

#include "usbh_core.h"
#include "usb_hub.h"

#ifdef __cplusplus
extern "C" {
#endif

void usbh_roothub_thread_wakeup(uint32_t usb_id, uint8_t port);
int usbh_hub_initialize(struct usbh_bus *usb);
struct usbh_hubport *usbh_get_roothub_port (struct usbh_bus *bus, unsigned int port);

#ifdef __cplusplus
}
#endif


#endif
