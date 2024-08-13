#ifndef USB_HOST_H_
#define USB_HOST_H_
#include <usb_osal.h>

int usbh_rndis_eth_tx(void *dataptr, size_t tot_len);
int usbh_rndis_eth_control(int cmd, void *args, size_t len);

#endif
