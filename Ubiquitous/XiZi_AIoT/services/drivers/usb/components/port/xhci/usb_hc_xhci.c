/*
 * Copyright : (C) 2022 Phytium Information Technology, Inc.
 * All Rights Reserved.
 *
 * This program is OPEN SOURCE software: you can redistribute it and/or modify it
 * under the terms of the Phytium Public License as published by the Phytium Technology Co.,Ltd,
 * either version 1.0 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the Phytium Public License for more details.
 *
 *
 * FilePath: usb_hc_xhci.c
 * Date: 2022-09-19 17:24:36
 * LastEditTime: 2022-09-19 17:24:36
 * Description:  This file is for xhci function implementation.
 *
 * Modify History:
 *  Ver   Who        Date         Changes
 * ----- ------     --------    --------------------------------------
 * 1.0   zhugengyu  2022/9/19   init commit
 * 1.1   zhugengyu  2022/10/9   add dumpers and fix command abort
 * 2.0   zhugengyu  2023/3/29   support usb3.0 device attached at roothub
 */


/*************************************************
File name: usb_hc_xhci.c
Description: the xhci functions to dock with the USB core layer.
Others: take CherryUSB v0.1.2/port/xhci/usb_hc_xhci.c for references
                https://gitee.com/phytium_embedded/phytium-free-rtos-sdk/blob/master/third-party/cherryusb/port/xhci/usb_hc_xhci.c
History: 
1. Date: 2024-06-17
Author: AIIT XUOS Lab
Modification: rewrite xhci functions to dock with USB core layer, so that the USB core can easily expand to other USB IP.
*************************************************/
#include "usb_hc_xhci.h"
#include "usbh_hub.h"
#include "xhci.h"

/************************** Constant Definitions *****************************/

/************************** Variable Definitions *****************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Function Prototypes ******************************/

/*****************************************************************************/
// static struct xhci_host xhci_host[CONFIG_USBHOST_XHCI_NUM];

__WEAK void usb_hc_low_level_init(uint32_t id)
{

}



__WEAK void *usb_hc_malloc(size_t size)
{
    return NULL;
}



__WEAK void *usb_hc_malloc_align(size_t align, size_t size)
{
    return NULL;
}



__WEAK void usb_hc_free()
{
}



/* one may get xhci register base address by PCIe bus emuration */
__WEAK unsigned long usb_hc_get_register_base(uint32_t id)
{
    return 0U;
}



static inline struct xhci_host* xhci_get_inst_of_port(struct usbh_hubport *hport) {
    USB_ASSERT(hport && hport->parent);
    struct usbh_bus *usb = hport->parent->usb;
    return (struct xhci_host*)usb->priv;
}


