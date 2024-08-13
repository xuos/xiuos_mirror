#ifndef RNDIS_SERVICE_H_
#define RNDIS_SERVICE_H_

#include "libipc.h"

IPC_SERVICES(IpcRndisServer, Ipc_usbh_rndis_eth_tx, Ipc_usbh_rndis_eth_control);

int ipc_usbh_rndis_eth_tx(struct Session* session, void *dataptr, size_t tot_len);
int ipc_usbh_rndis_eth_control(struct Session* session, int cmd, void *args, size_t len);

#endif

