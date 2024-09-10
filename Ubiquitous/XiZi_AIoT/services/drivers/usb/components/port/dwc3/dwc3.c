#include "dwc3.h"
#include "usb_config.h"


void dwc3_of_parse(struct dwc3 *dwc){

}



int dwc3_host_init(struct dwc3 *dwc){
    return 0;
}



enum usb_phy_interface usb_get_phy_mode(uint32_t id){
    return USBPHY_INTERFACE_MODE_UTMIW;
}



