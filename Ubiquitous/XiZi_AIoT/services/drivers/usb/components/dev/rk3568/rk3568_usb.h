#ifndef RK3568_USB_H_
#define RK3568_USB_H_

#include "dwc3.h"

int dwc3_generic_host_probe(uint32_t id);
int dwc3_generic_probe(uint32_t id);

#endif
