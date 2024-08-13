#include "usb_host.h"
#include "usyscall.h"
#include "libipc.h"
#include "rndis_service.h"

/* IPC rndis server */
int IPC_DO_SERVE_FUNC(Ipc_usbh_rndis_eth_tx)(void *dataptr, size_t *tot_len){
    return usbh_rndis_eth_tx(dataptr, *tot_len);
}

int IPC_DO_SERVE_FUNC(Ipc_usbh_rndis_eth_control)(int *cmd, void *args, size_t *len){
    return usbh_rndis_eth_control(*cmd, args, *len);
}

IPC_SERVER_INTERFACE(Ipc_usbh_rndis_eth_tx, 2);
IPC_SERVER_INTERFACE(Ipc_usbh_rndis_eth_control, 3);

IPC_SERVER_REGISTER_INTERFACES(IpcRndisServer, 2, Ipc_usbh_rndis_eth_tx, Ipc_usbh_rndis_eth_control);

int ipc_rndis_server_init(void)
{
    if (register_server("RndisServer") < 0) {
        printf("register server name: %s failed.\n", "RndisServer");
        return -1;
    }
    ipc_server_loop(&IpcRndisServer);

    return 0;
}


/* usb main*/
int main(){
    ipc_rndis_server_init();
    return 0;
}

