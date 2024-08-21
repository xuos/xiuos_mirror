/* FreeRTOS kernel includes. */

/*************************************************
File name: rndis_host.c
Description: adopt cherry USB to XiZi AIOT.
Others: CherryUSB v0.10.2/CherryUSB/third_party/FreeRTOS-10.4/rndis_host/rndis_host.c for references
                https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/third_party/FreeRTOS-10.4/rndis_host/rndis_host.c

History:
1. Date: 2024-07-22
Author: AIIT XUOS Lab
Modification: Modify rndis_host.c according to 
        https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/third_party/FreeRTOS-10.4/rndis_host/rndis_host.c
        https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/third_party/rt-thread-4.1.1/rndis_host/rndis_host_lwip2.1.2.c
        and https://github.com/longtengmcu/USB-HOST-driver-4G-rndis-device/components/drivers/usb/usbhost/class/rndis_dev.c (Zhaoshimin).

2. Date: 2024-07-23
Author: AIIT XUOS Lab
Modification: rndis bulk transfer buffer uses physical addresses.

3. Date: 2024-07-23
Author: AIIT XUOS Lab
Modification: Modify MessageLength in usbh_rndis_eth_tx, see https://github.com/cherry-embedded/CherryUSB.

4. Date: 2024-07-24
Author: AIIT XUOS Lab
Modification: Modify IPC-related functions in rndis.
*************************************************/
#include <usb_osal.h>
#include "usbh_core.h"
#include "usbh_rndis.h"
#include "rndis_protocol.h"
#include "usyscall.h"

/* define the rdnis device state*/
#define RNDIS_BUS_UNINITIALIZED 0
#define RNDIS_BUS_INITIALIZED   1
#define RNDIS_INITIALIZED       2
#define RNDIS_DATA_INITIALIZED  3

#define USB_ETH_MTU             (1500 + 14)
#define RNDIS_THREAD_STACK_SIZE (4096)

#define NIOCTL_GADDR        0x01
#define MAX_ADDR_LEN       6
/* rndis device keepalive time 5000ms*/
#define RNDIS_DEV_KEEPALIVE_TIMEOUT 5000
/*should be the usb Integer multiple of maximum packet length  N*64*/
#define RNDIS_ETH_BUFFER_LEN      (sizeof(rndis_data_packet_t) + USB_ETH_MTU + 42)
/* The maximum number of concatenated REMOTE_NDIS_PACKET_MSG messages in a single bus transfer to it, see MaxPacketsPerTransfer in REMOTE_NDIS_INITIALIZE_CMPLT. */
#define RNDIS_RXETH_BUFFER_LEN    (RNDIS_ETH_BUFFER_LEN * 1)

/* Static Variable Definition*/
static struct usbh_rndis *s_rndis_class_ptr;

//USB_NOCACHE_RAM_SECTION uint8_t tx_buffer[RNDIS_ETH_BUFFER_LEN];
//USB_NOCACHE_RAM_SECTION uint8_t rx_buffer[RNDIS_RXETH_BUFFER_LEN];
//static uint8_t *rx_buf_ptr;
static uint8_t *tx_buffer;
static uint8_t *tx_buffer_phy;
static uint8_t *rx_buffer;
static uint8_t *rx_buffer_phy;

usb_osal_sem_t mutex_sem_handle;
usb_osal_thread_t timer_handle;
usb_osal_thread_t data_recv_task_handle;


__WEAK int lwip_rndis_device_linkchange(bool up)
{
    return 0;
}

__WEAK int lwip_rndis_data_recv(void *dataptr, size_t len)
{
    return 0;
}

static void rndis_dev_keepalive_timeout(void *pdata)
{
    int ret;

    while (1) {
        usb_osal_msleep(RNDIS_DEV_KEEPALIVE_TIMEOUT);

        usb_osal_sem_take(mutex_sem_handle, USB_OSAL_WAITING_FOREVER);
        ret = usbh_rndis_keepalive(s_rndis_class_ptr);
        usb_osal_sem_give(mutex_sem_handle);
        if (ret < 0) {
            printf("rndis dev keepalive timeout!\n");
        }
    }
}

static void usbh_rndis_data_recv_entry(void *pdata)
{
    int ret = 0;
    rndis_data_packet_t *pmsg;
    int pmg_offset;
    int recount = 5;
    uint8_t data[4];
    uint32_t info_len = 0;

    struct usbh_rndis *rndis_class = (struct usbh_rndis *)pdata;

    if (!rndis_class->link_status) {
        printf("linkdown, drop pkg\r\n");
        while(recount--) {
            ret = usbh_rndis_query_msg_transfer(rndis_class, OID_GEN_MEDIA_CONNECT_STATUS, sizeof(data), data, &info_len);
            if (ret < 0) {
                continue;;
            }
            if (NDIS_MEDIA_STATE_CONNECTED == data[0]) {
                s_rndis_class_ptr->link_status = true;
                lwip_rndis_device_linkchange(true);
                printf("linkup, drop pkg\r\n");
                break;
            } else {
                s_rndis_class_ptr->link_status = false;
                lwip_rndis_device_linkchange(false);
            }
            usb_osal_msleep(100);
        }
    }

    while (1) {
        pmg_offset = 0;
        ret = usbh_rndis_bulk_in_transfer(rndis_class, rx_buffer_phy, RNDIS_RXETH_BUFFER_LEN, USB_OSAL_WAITING_FOREVER);
        if (ret <= 0) {
            usb_osal_msleep(1);
            continue;
        }
        while (ret > 0) {
            pmsg = (rndis_data_packet_t *)(rx_buffer + pmg_offset);
            if (pmsg->MessageType == REMOTE_NDIS_PACKET_MSG) {
                lwip_rndis_data_recv((uint8_t *)(&pmsg->DataOffset) + pmsg->DataOffset, pmsg->DataLength);
                pmg_offset += pmsg->MessageLength;
                ret -= pmsg->MessageLength;
            }
        }
    }
}

void usbh_rndis_run(struct usbh_rndis *rndis_class)
{
    uintptr_t vaddr, paddr;
    int ret;

    s_rndis_class_ptr = rndis_class;

    vaddr = USB_MEM_VIRADDR_ALLOC;
    paddr = 0;
    tx_buffer = (uint8_t *)vaddr;
    ret = naive_mmap(&vaddr, &paddr, RNDIS_ETH_BUFFER_LEN, true);
    if(ret != 0){
        USB_LOG_ERR("tx_buf_ptr allocate error, ret: %d\n", ret);
        return;
    }
    tx_buffer_phy = (uint8_t *)paddr;
    USB_LOG_DBG("usbh_rndis_run tx_buffer=%lx tx_buffer_phy=%08lx\n", tx_buffer, tx_buffer_phy);

    vaddr = USB_MEM_VIRADDR_ALLOC;
    paddr = 0;
    rx_buffer = (uint8_t *)vaddr;
    ret = naive_mmap(&vaddr, &paddr, RNDIS_RXETH_BUFFER_LEN, true);
    if(ret != 0){
        USB_LOG_ERR("rx_buf_ptr allocate error, ret: %d\n", ret);
        return;
    }
    rx_buffer_phy = (uint8_t *)paddr;
    USB_LOG_DBG("usbh_rndis_run rx_buffer=%lx rx_buffer_phy=%08lx\n", rx_buffer, rx_buffer_phy);

    mutex_sem_handle = usb_osal_sem_create(0);
    if (NULL == mutex_sem_handle) {
        printf("mutex semaphore creat faile!\r\n");
        return;
    }

    timer_handle = usb_osal_thread_create("keepalive", RNDIS_THREAD_STACK_SIZE, 5, rndis_dev_keepalive_timeout, rndis_class);
    if (NULL == timer_handle) {
        printf("timer creation failed!\n");
        return;
    }

    data_recv_task_handle = usb_osal_thread_create("rndis_recv", RNDIS_THREAD_STACK_SIZE, 5, usbh_rndis_data_recv_entry, rndis_class);
    if (NULL == data_recv_task_handle) {
        printf("rndis_lwip_rx Task creation failed!\n");
        return;
    }
}

void usbh_rndis_stop(struct usbh_rndis *rndis_class)
{
    usb_osal_thread_delete(data_recv_task_handle);
    usb_osal_thread_delete(timer_handle);
    usb_osal_sem_delete(mutex_sem_handle);
    printf("rndis dev stop!\n");
}

static int rndis_msg_data_send(struct usbh_rndis *rndis_class, uint8_t *buffer,
                               int nbytes)
{
    int ret = 0;
    int len = 0;
    usb_osal_sem_take(mutex_sem_handle, USB_OSAL_WAITING_FOREVER);
    len = usbh_rndis_bulk_out_transfer(rndis_class, buffer, nbytes, 5000);
    usb_osal_sem_give(mutex_sem_handle);
    if (len != nbytes) {
        printf("rndis msg send fail\r\n");
        ret = -EBUSY;
    }
    return ret;
}

int usbh_rndis_eth_tx(void *dataptr, size_t tot_len)
{
    uint8_t *buffer;
    rndis_data_packet_t *hdr;
    int ret;
    int recount = 5;
    uint8_t data[4];
    uint32_t info_len = 0;

    if (!s_rndis_class_ptr->link_status) {
        printf("linkdown, drop pkg\r\n");
        while (recount--) {
            ret = usbh_rndis_query_msg_transfer(s_rndis_class_ptr, OID_GEN_MEDIA_CONNECT_STATUS, sizeof(data), data, &info_len);
            if (ret < 0) {
                return -EBUSY;
            }
            if (NDIS_MEDIA_STATE_CONNECTED == data[0]) {
                s_rndis_class_ptr->link_status = true;
                lwip_rndis_device_linkchange(true);
                printf("linkup, drop pkg\r\n");
                break;
            } else {
                s_rndis_class_ptr->link_status = false;
                lwip_rndis_device_linkchange(false);
            }
            usb_osal_msleep(100);
        }
        return 0;
    }

    USB_ASSERT((tot_len + sizeof(rndis_data_packet_t)) < RNDIS_ETH_BUFFER_LEN);
    if (tot_len > RNDIS_ETH_BUFFER_LEN) {
        printf("RNDIS MTU is:%d, but the send packet size is %d\r\n", RNDIS_ETH_BUFFER_LEN, tot_len);
        tot_len = RNDIS_ETH_BUFFER_LEN;
    }

    hdr = (rndis_data_packet_t *)tx_buffer;
    memset(hdr, 0, sizeof(rndis_data_packet_t));
    hdr->MessageType   = REMOTE_NDIS_PACKET_MSG;
    hdr->MessageLength = sizeof(rndis_data_packet_t) + tot_len;
    hdr->DataOffset    = sizeof(rndis_data_packet_t) - sizeof(rndis_generic_msg_t);
    hdr->DataLength    = tot_len;

    buffer = (uint8_t *)(tx_buffer + sizeof(rndis_data_packet_t));
    memcpy(buffer, dataptr, tot_len);

    /* if message length is the multiple of wMaxPacketSize, we should add a short packet to tell device transfer is over. */
    if (!(hdr->MessageLength % s_rndis_class_ptr->ep_mps)) {
        hdr->MessageLength += 1;
    }

    return rndis_msg_data_send(s_rndis_class_ptr, (uint8_t *)tx_buffer_phy, hdr->MessageLength);
}

int usbh_rndis_eth_control(int cmd, void *args, size_t len)
{
    switch (cmd) {
        case NIOCTL_GADDR:
            /* get mac address */
            if (args) {
                memcpy(args, s_rndis_class_ptr->mac, MAX_ADDR_LEN);
            } else {
                return -EINVAL;
            }
            break;

        default:
            break;
    }

    return 0;
}

