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
#include "usyscall.h"


#define USB_MEM_ALIGNX __attribute__((aligned(CONFIG_USB_ALIGN_SIZE)))

/*The usb virtual address offset 0x1000 corresponds to the function naive_mmap. */
extern uintptr_t usb_mem_base_viraddr;
#define USB_MEM_VIRADDR_ALLOC    (usb_mem_base_viraddr += 0x1000)

#define MEM_POOL_SIZE 128

void *usb_hc_malloc(size_t size);
void usb_hc_free();
void *usb_hc_malloc_align(size_t align, size_t size);
int usb_mmap(uintptr_t* vaddr, uintptr_t* paddr, int len, bool is_dev);

#define usb_malloc(size)                    usb_hc_malloc(size)
#define usb_free(ptr)                       usb_hc_free(ptr)
#define usb_align(align, size)              usb_hc_malloc_align(align, size)  

struct usb_mem_page{
    uintptr_t vir_addr;
    uintptr_t phy_addr;

};

struct usb_mem_pool{
    int header;
    int tail;
    struct usb_mem_page pages[MEM_POOL_SIZE];
};

typedef struct usb_mem_page *usb_mem_page_t;
typedef struct usb_mem_pool *usb_mem_pool_t;

int usb_mem_data_pool_init();
void usb_mem_data_pool_destory();
int usb_alloc_mem_data_page(usb_mem_page_t page);
void usb_free_mem_data_page(usb_mem_page_t page);
int usb_used_page_num_mem_pool(usb_mem_pool_t mem_pool);
uintptr_t usb_mem_data_page_phy2vir(uintptr_t phy_addr);


#endif
