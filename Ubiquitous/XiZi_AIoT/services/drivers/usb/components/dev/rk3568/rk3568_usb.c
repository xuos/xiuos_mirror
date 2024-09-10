#include "rk3568_usb.h"


struct dwc3 dwc3_rk3568[CONFIG_USBHOST_XHCI_NUM];


int dwc3_generic_host_probe(uint32_t id){
    return 0;
}


int dwc3_generic_probe(uint32_t id){
    return 0;
}