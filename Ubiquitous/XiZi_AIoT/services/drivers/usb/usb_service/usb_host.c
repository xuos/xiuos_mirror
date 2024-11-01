#include "usb_host.h"
#include "usb_mem.h"
#include "usb_hc_xhci.h"
#include "usyscall.h"
#include "libipc.h"
#include "rndis_service.h"
#include "lwip_rndis_service.h"
#include <stdlib.h>

static struct usbh_bus usb[USB3_NUM];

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

int ipc_rndis_server_init(void *para)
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

int ipc_lwip_client_init(void *para)
{
    struct Session *session;

    session = usb_malloc(sizeof(struct Session));
    if (NULL == session) {
        printf("No memory to alloc for LWIPServer session\r\n");
        return -ENOMEM;
    }

    while (connect_session(session, "LWIPServer", 4096) < 0) {
        usb_osal_msleep(1000);
    }
    printf("connect LWIPServer session success.\r\n");
    g_session_lwip = session;

    return 0;
}

int lwip_rndis_data_recv(void *dataptr, size_t len)
{
    struct Session* session = g_session_lwip;
    return ipc_lwip_rndis_data_recv(session, dataptr, len);
}

void ipc_rndis_init(void){
    int tid;
    int tid_client;

    tid = thread(ipc_rndis_server_init, "ipc_rndis_server", NULL);
    if(tid < 0){
        printf("create thread ipc_rndis_server failed.\r\n");
    }

    tid_client = thread(ipc_lwip_client_init, "ipc_rndis_lwip_client", NULL);
    if(tid < 0){
        printf("create thread ipc_rndis_server failed.\r\n");
    }
}

static void usb_check_phymode(int id)
{
#define PIPE_PHY_GRF0 0xFDC70000
#define PIPE_PHY_GRF1 0xFDC80000
#define PIPE_PHY_GRF_PIPE_CON0 0x00
#define PIPE_PHY_GRF_PIPE_CON3 0x0C
#define PIPE_PHY_GRF_VIRADDR_BASE 0x0000002100000000ULL
    void *base = (void *)PIPE_PHY_GRF0;
    void *base_vir = (void *)PIPE_PHY_GRF_VIRADDR_BASE;
    uint32_t con0;
    uint32_t con3;

    if (USB3_0_ID == id) {
        base = (void *)PIPE_PHY_GRF0;
    }
    if (USB3_1_ID == id) {
        base = (void *)PIPE_PHY_GRF1;
    }

    if(!mmap((uintptr_t)base_vir, (uintptr_t)base, 0xFF, true)){
        USB_LOG_ERR("usb_check_phy mmap fail\n");
    }

    con0 = readl ( base_vir + PIPE_PHY_GRF_PIPE_CON0 );
    con3 = readl ( base_vir + PIPE_PHY_GRF_PIPE_CON3 );
    USB_LOG_DBG("usb_check_phy PIPE_PHY_GRF_PIPE_CON0=%08X PIPE_PHY_GRF_PIPE_CON3=%08X\n", con0, con3);
    if ( !( (con0 & 0x000C) == 0x0004 && (con3 & 0x8000) == 0) ) {
        USB_LOG_ERR("usb_check_phy PIPE_PHY_GRF_PIPE_CON0=%08X and CON3=%08X is not USB3 mode\n", con0, con3);
    }
}

static void usb_init(int id)
{
    if (0 == usbh_initialize(id, &usb[id])){
        printf("Init cherryusb host successfully.\r\n");
    }
    else{
        printf("Init cherryusb host failed.\r\n");
    }
}

/* usb main*/
int main(int argc, char* argv[])
{
    int id = USB3_0_ID;

    if (argc >= 2) {
        id = atoi(argv[1]);
        if (id >= USB3_NUM) {
            printf("Invalid usb3 id(%d).\r\n", id);
            return -EINVAL;
        }
    }
    printf("main usb3 id=%d init.\r\n", id);

    usb_check_phymode(id);
    usb_init(id);
#if 0    //debug
    ipc_rndis_init();
#endif
    while (1){
        usb_osal_msleep(1000);
    }

    return 0;
}

