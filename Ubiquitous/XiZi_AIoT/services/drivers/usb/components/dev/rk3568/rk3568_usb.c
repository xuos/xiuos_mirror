/*************************************************
File name: rk3568_usb.c
Description: the dwc3 host probe function adapted to xiuos.
Others: take RK3568 codes uboot\drivers\usb\dwc3\dwc3-generic.c
*************************************************/
#include "rk3568_usb.h"
#include "usb_hc_xhci.h"


struct dwc3 dwc3_rk3568[CONFIG_USBHOST_XHCI_NUM];


static uint32_t usb_get_maximum_speed(uint32_t id)
{
	return USB_SPEED_SUPER;
}

static enum usb_dr_mode usb_get_dr_mode(uint32_t id)
{
	return USB_DR_MODE_HOST;
}


int dwc3_generic_host_probe(uint32_t id)
{
	struct dwc3 *dwc3;

	USB_LOG_DBG("%s usb3.0 id=%d\r\n", __func__, id);
	USB_ASSERT(id < CONFIG_USBHOST_XHCI_NUM);
	dwc3 = &(dwc3_rk3568[id]);
	memset(dwc3, 0, sizeof(*dwc3));
	dwc3->id = id;

	return dwc3_generic_probe(dwc3);
}


int dwc3_generic_probe(struct dwc3 *dwc3)
{
	int rc;
	uintptr_t base;
	uintptr_t base_vir;
	int len;

	dwc3->maximum_speed = usb_get_maximum_speed(dwc3->id);
	dwc3->dr_mode = usb_get_dr_mode(dwc3->id);

	dwc3_of_parse(dwc3);

	/* TODO: */
	rc = dwc3_setup_phy(NULL, NULL, NULL);
	if (rc)
		return rc;

	base = usb_hc_get_register_base(dwc3->id);
	base_vir = usb_hc_get_register_vir_base(dwc3->id);

	dwc3->regs = (void *)base + DWC3_GLOBALS_REGS_START;
	dwc3->regs_vir = (void *)base_vir + DWC3_GLOBALS_REGS_START;
	len = DWC3_OTG_REGS_END - DWC3_GLOBALS_REGS_START + 1;

	if(!mmap((uintptr_t)dwc3->regs_vir, (uintptr_t)dwc3->regs, len, true)){
		USB_LOG_ERR("%s mmap fail\r\n", __func__);
		return -ENOMEM;
	}

	rc =  dwc3_init(dwc3);
	if (rc) {
		return rc;
	}

	return 0;
}