#include "libipc.h"
#include "rndis_service.h"

IPC_INTERFACE(Ipc_usbh_rndis_eth_tx, 2, dataptr, tot_len, *(size_t *)tot_len, sizeof(size_t));
int ipc_usbh_rndis_eth_tx(struct Session* session, void *dataptr, size_t tot_len){
    return IPC_CALL(Ipc_usbh_rndis_eth_tx)(session, dataptr, &tot_len);
}

IPC_INTERFACE(Ipc_usbh_rndis_eth_control, 3, cmd, args, len, sizeof(int), *(size_t *)len, sizeof(size_t));
int ipc_usbh_rndis_eth_control(struct Session* session, int cmd, void *args, size_t len){
    return IPC_CALL(Ipc_usbh_rndis_eth_control)(session, &cmd, args, &len);
}

