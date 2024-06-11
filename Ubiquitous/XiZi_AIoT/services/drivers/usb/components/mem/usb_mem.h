/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef USB_MEM_H_
#define USB_MEM_H_

#include <stddef.h>
#include "usb_config.h"

#define USB_MEM_ALIGNX __attribute__((aligned(CONFIG_USB_ALIGN_SIZE)))

void *usb_hc_malloc(size_t size);
void usb_hc_free();
void *usb_hc_malloc_align(size_t align, size_t size);

#define usb_malloc(size)                    usb_hc_malloc(size)
#define usb_free(ptr)                       usb_hc_free(ptr)
#define usb_align(align, size)              usb_hc_malloc_align(align, size)  


#endif
