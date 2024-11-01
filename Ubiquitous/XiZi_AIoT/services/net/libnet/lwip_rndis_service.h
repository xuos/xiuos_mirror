/*
 * Copyright (c) 2020 AIIT XUOS Lab
 * XiUOS is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *        http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 */
/*************************************************
History: 
1. Date: 2024-08-14
Author: AIIT XUOS Lab
Modification: New file lwip_rndis_service.h, in order to avoid rndis compiling other module functions.
        Refer to $(KERNEL_ROOT)/services/net/libnet/lwip_service.h.
*************************************************/
#ifndef LWIP_RNDIS_SERVICE_H
#define LWIP_RNDIS_SERVICE_H

#include "libipc.h"

IPC_SERVICES(IpcLWIPServer, Ipc_socket, Ipc_bind,Ipc_connect,Ipc_listen,Ipc_accept,
            Ipc_read, Ipc_recv, Ipc_recfrom, Ipc_sendto, Ipc_send, Ipc_write, Ipc_close, Ipc_setsockopt,
            Ipc_lwip_rndis_data_recv);

// The interface between lwip and rndis
int ipc_lwip_rndis_data_recv(struct Session* session, void *dataptr, size_t len);

#endif /* LWIP_RNDIS_SERVICE_H */
