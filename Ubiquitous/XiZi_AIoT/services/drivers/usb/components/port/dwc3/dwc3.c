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



int dwc3_setup_phy(void *dev, struct phy **array, int *num_phys){
    return 0;
}



void dwc3_cache_hwparams(struct dwc3 *dwc){

}



int dwc3_core_init(struct dwc3 *dwc){
    return 0;
}



int dwc3_event_buffers_setup(struct dwc3 *dwc){
    return 0;
}



int dwc3_core_init_mode(struct dwc3 *dwc){
    return 0;
}



void dwc3_set_mode(struct dwc3 *dwc, uint32_t mode){

}



int dwc3_init(struct dwc3 *dwc){
    return 0;
}
