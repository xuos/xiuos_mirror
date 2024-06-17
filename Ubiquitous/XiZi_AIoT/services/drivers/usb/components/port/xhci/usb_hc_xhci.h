#ifndef USB_HC_XHCI_H_
#define USB_HC_XHCI_H_

#include "xhci.h"
#include "usbh_core.h"

#ifdef __cplusplus
extern "C" {
#endif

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


#ifdef __cplusplus
}
#endif


#endif
