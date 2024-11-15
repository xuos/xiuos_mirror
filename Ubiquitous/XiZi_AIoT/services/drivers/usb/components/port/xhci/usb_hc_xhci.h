/*
 * Copyright : (C) 2022 Phytium Information Technology, Inc.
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
 * FilePath: usb_hc_xhci.h
 * Date: 2022-07-19 09:26:25
 * LastEditTime: 2022-07-19 09:26:25
 * Description:  This file is for xhci data structure definition.
 *
 * Modify History:
 *  Ver   Who        Date         Changes
 * ----- ------     --------    --------------------------------------
 * 1.0   zhugengyu  2022/9/19   init commit
 * 2.0   zhugengyu  2023/3/29   support usb3.0 device attached at roothub
 */

 /*************************************************
File name: usb_hc_xhci.h
Description: the xhci functions to dock with the USB core layer.
Others: take CherryUSB v0.1.2/port/xhci/usb_hc_xhci.h for references
                https://gitee.com/phytium_embedded/phytium-free-rtos-sdk/blob/master/third-party/cherryusb/port/xhci/usb_hc_xhci.h
History: 
1. Date: 2024-06-17
Author: AIIT XUOS Lab
Modification: rewrite xhci functions to dock with USB core layer, so that the xhci can unbind the USB core.
    It means the USB core can be esily dock with to other USB IP in future. 
*************************************************/

#ifndef USB_HC_XHCI_H_
#define USB_HC_XHCI_H_

#include "xhci.h"
#include "usbh_core.h"

#include "libipc.h"
#include "libserial.h"
#include "usyscall.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 
 * Address of USB3 host control base Register in RK3568. 
 * USB3_ADDR_OFFSET_UPPER_BOUND can be found in <Rockchip RK3568 Technical Reference Manual, Revision 1.0> Part 2,  
 * Table 16-1 USB3 Address Mapping. 
 */
#define USB3_NUM                        2
#define USB3_0_ID                       0
#define USB3_1_ID                       1
#define USB3_0_BASE_ADDR                0xFCC00000
#define USB3_1_BASE_ADDR                0xFD000000
#define USB3_ADDR_OFFSET_UPPER_BOUND    0x08000
/*
 * The size of all DWC3 registers (including OTG regs) is 0xC00. However, the XiZi AIOT requires the I/O memory size to be aligned to 4096. 
 * So we define USB3_DWC3_ADDR_GAP as 0x01000.
 */
#define USB3_DWC3_ADDR_GAP              0x01000 

/* Deivce memory layout */
#define DEV_PHYMEM_BASE                 (0x00000000F0000000ULL)
#define DEV_VRTMEM_BASE                 (0x00000020F0000000ULL)
#define USB3_0_VIRADDR_BASE             (DEV_VRTMEM_BASE - DEV_PHYMEM_BASE + USB3_0_BASE_ADDR)
#define USB3_1_VIRADDR_BASE             (DEV_VRTMEM_BASE - DEV_PHYMEM_BASE + USB3_1_BASE_ADDR)

#define USB3_0_INTERRUPT_NO             201
#define USB3_1_INTERRUPT_NO             202

/**
 * @brief xHCI host controller hardware init.
 *
 * @return On success will return 0, and others indicate fail.
 */
int xhci_usb_hc_init(uint32_t id);

/**
 * @brief Get frame number.
 *
 * @return frame number.
 */
uint16_t xhci_usbh_get_frame_number(void);
/**
 * @brief control roothub.
 *
 * @param usb usb bus instance
 * @param setup setup request buffer.
 * @param buf buf for reading response or write data.
 * @return On success will return 0, and others indicate fail.
 */
int xhci_usbh_roothub_control(struct usbh_bus *usb, struct usb_setup_packet *setup, uint8_t *buf);

/**
 * @brief get port speed.
 *
 * @param hport Hub of USB device.
 * @param port Port index.
 * @return On success will return speed, and others indicate fail.
 */
uint8_t xhci_usbh_get_port_speed(struct usbh_hub *hub, const uint8_t port);

/**
 * @brief reconfig endpoint pipe.
 *
 * @param pipe A memory allocated for pipe.
 * @param dev_addr device address.
 * @param ep_mps endpoint max packet size.
 * @param mult endpoint additional transcation
 * @return On success will return 0, and others indicate fail.
 */
int xhci_usbh_ep_pipe_reconfigure(struct usbh_bus *usb, usbh_pipe_t pipe, uint8_t dev_addr, uint8_t ep_mps, uint8_t mult);

/**
 * @brief Allocate pipe for endpoint
 *
 * @param pipe A memory location provided by the caller in which to save the allocated pipe.
 * @param ep_cfg Describes the endpoint info to be allocated.
 * @return  On success will return 0, and others indicate fail.
 */
int xhci_usbh_pipe_alloc(usbh_pipe_t *pipe, const struct usbh_endpoint_cfg *ep_cfg);

/**
 * @brief get device address.
 *
 * @param pipe A memory allocated for pipe.
 * @return On success will return device address, and others indicate fail.
 */
int usbh_get_xhci_devaddr(usbh_pipe_t *pipe);

/**
 * @brief Free a pipe in which saves endpoint info.
 *
 * @param pipe A memory location provided by the caller in which to free the allocated endpoint info.
 * @return On success will return 0, and others indicate fail.
 */
int xhci_usbh_pipe_free(usbh_pipe_t pipe);

/**
 * @brief Submit a usb transfer request to an xHCI endpoint.
 *
 * If timeout is not zero, this function will be in poll transfer mode,
 * otherwise will be in async transfer mode.
 *
 * @param urb Usb request block.
 * @return  On success will return 0, and others indicate fail.
 */
int xhci_usbh_submit_urb(struct usbh_urb *urb);

/**
 * @brief Cancel a transfer request.
 *
 * This function will call When calls usbh_submit_urb and return -ETIMEOUT or -ESHUTDOWN.
 *
 * @param urb Usb request block.
 * @return  On success will return 0, and others indicate fail.
 */
int xhci_usbh_kill_urb(struct usbh_urb *urb);

void XHCI_USBH_IRQHandler(void *param);

__WEAK unsigned long usb_hc_get_register_base(uint32_t id);

__WEAK int usb_hc_get_register_id(unsigned long base_addr);

__WEAK unsigned long usb_hc_get_register_vir_base(uint32_t id);

int bind_xhci_intr(void *para);
int create_xhci_intr_service(void *para);

IPC_SERVICES(IpcXhciIntrHandler, Ipc_xhci_intr);

#ifdef __cplusplus
}
#endif


#endif
