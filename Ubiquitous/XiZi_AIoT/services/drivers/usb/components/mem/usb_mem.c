#include <libmem.h>
#include "usb_mem.h"

/*************************************************
File name: usb_mem.c
Description: support usb memory management
Others: take CherryUSB v0.1.2/CherryUSB/port/xhci/usb_hc_xhci.c for references
                https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/port/xhci/usb_hc_xhci.c
History: 
1. Date: 2024-06-12
Author: AIIT XUOS Lab
Modification: re-develop usb_hc_malloc, usb_hc_malloc_align and usb_hc_free functions
*************************************************/


void *usb_hc_malloc(size_t size){
    void *result = malloc(size);

    if (result)
    {
        memset(result, 0U, size);
    }

    return result;
}


void *usb_hc_malloc_align(size_t align, size_t size)
{
    size_t flag, adj_size;

    flag = align & (align - 1);

/* 
 * align should be a power of 2. 
 */
    if(flag != 0)
        return NULL;

    adj_size = (size + (align - 1)) &~ (align);

    void *result = malloc(size);

    if (result)
    {
        memset(result, 0U, size);
    }

    return result;
}

void usb_hc_free(void* ptr){
    if(ptr != NULL)
        free(ptr);
}


usb_dir_page_t usb_alloc_dir_page(int len, int flag, int headroom_len){
    return NULL;
}



void usb_free_dir_page(usb_dir_page_t page){

}