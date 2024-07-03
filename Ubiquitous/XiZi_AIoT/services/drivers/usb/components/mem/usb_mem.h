/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * 
 */


/*************************************************
File name: usb_mem.h
Description: support usb memory management
Others: take CherryUSB v0.10.2/CherryUSB/cherryusb_config_template.h for references
                https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/cherryusb_config_template.h
History: 
1. Date: 2024-06-12
Author: AIIT XUOS Lab
Modification: Use usb_malloc, usb_free and usb_align functions
*************************************************/


#ifndef USB_MEM_H_
#define USB_MEM_H_

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "usb_config.h"

#define USB_MEM_ALIGNX __attribute__((aligned(CONFIG_USB_ALIGN_SIZE)))

void *usb_hc_malloc(size_t size);
void usb_hc_free();
void *usb_hc_malloc_align(size_t align, size_t size);

#define usb_malloc(size)                    usb_hc_malloc(size)
#define usb_free(ptr)                       usb_hc_free(ptr)
#define usb_align(align, size)              usb_hc_malloc_align(align, size)  

struct usb_dir_page{
    uint64_t vir_addr;
    uint64_t phy_addr;
    uint32_t size;
    uint32_t len;
    uint32_t flag;
    uint32_t headroom_len;
}__PACKED;

typedef struct usb_dir_page *usb_dir_page_t;

usb_dir_page_t usb_alloc_dir_page(int len, int flag, int headroom_len);
void usb_free_dir_page(usb_dir_page_t page);



#endif
