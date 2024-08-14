#include "usb_host.h"
#include "usb_mem.h"
#include "usyscall.h"
#include "libipc.h"
#include "rndis_service.h"
#include "lwip_rndis_service.h"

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

/* IPC lwip client */
struct Session *g_session_lwip = NULL;

int ipc_lwip_client_init(void)
{
    struct Session *session;

    session = usb_malloc(sizeof(struct Session));
    if(connect_session(session, "LWIPServer", 4096) < 0) {
        printf("connect session failed\n");
        return -1;
    }
    g_session_lwip = session;

    return 0;
}

int lwip_rndis_data_recv(void *dataptr, size_t len)
{
    struct Session* session = g_session_lwip;
    return ipc_lwip_rndis_data_recv(session, dataptr, len);
}

/* usb main*/
int main(){
    ipc_lwip_client_init();
    ipc_rndis_server_init();
    return 0;
}

