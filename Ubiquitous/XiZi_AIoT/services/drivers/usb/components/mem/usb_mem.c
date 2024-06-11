#include <libmem.h>
#include "usb_mem.h"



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