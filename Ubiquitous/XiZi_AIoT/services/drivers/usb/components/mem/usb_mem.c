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
2. Date: 2024-08-21
Author: AIIT XUOS Lab
Modification: The usb memory virtual address base address uses 0x1000000000, refer to XiZi virtual memory distribution.
*************************************************/

/* The usb memory virtual address base address uses 0x1000000000, refer to XiZi virtual memory distribution.*/
uintptr_t usb_mem_base_viraddr = 0x1000000000;

struct usb_mem_pool usb_mem_data_pool;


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

int usb_mmap(uintptr_t* vaddr, uintptr_t* paddr, int len, bool is_dev)
{
    return naive_mmap(vaddr, paddr, len, false);
}

int usb_mem_data_pool_init(){
    int rc, count;
    uintptr_t phy_addr, vir_addr;

    memset(&usb_mem_data_pool, 0, sizeof(usb_mem_data_pool));
    
    count = 0;
    while(count < MEM_POOL_SIZE){
        vir_addr = USB_MEM_VIRADDR_ALLOC;
        usb_mem_data_pool.pages[count].vir_addr = vir_addr;

        rc = usb_mmap(&vir_addr, &phy_addr, 4096, true);

        if(rc != 0)
            goto mmap_error;

        usb_mem_data_pool.pages[count].phy_addr = phy_addr;

        count++;
    }

    return 0;

mmap_error:
    return -1;

}


void usb_mem_data_pool_destory(){

}


int usb_alloc_mem_data_page(usb_mem_page_t page){
    usb_mem_page_t selected_page;
    int header, tail;

    header = usb_mem_data_pool.header;
    tail = usb_mem_data_pool.tail;


/* 
 * Check whether the memory pool is full or not.
 */

    if((tail + 1) % MEM_POOL_SIZE == header)
        return -1;

    selected_page = &usb_mem_data_pool.pages[tail];
    tail++;

    memcpy(page, selected_page, sizeof(struct usb_mem_page));

    if(tail == MEM_POOL_SIZE)
        tail = 0;

    usb_mem_data_pool.tail = tail;

    return 0;
}



void usb_free_mem_data_page(usb_mem_page_t page){
    usb_mem_page_t selected_page;
    int header, tail;

    header = usb_mem_data_pool.header;
    tail = usb_mem_data_pool.tail;

/* 
 * Check whether the memory pool is full or not.
 */
    if((header + 1) % MEM_POOL_SIZE == tail)
        return;

    selected_page = &usb_mem_data_pool.pages[header];
    selected_page->vir_addr = page->vir_addr;
    selected_page->phy_addr = page->phy_addr;

    header++;

    if(header == MEM_POOL_SIZE)
        header = 0;

    usb_mem_data_pool.header = header;
}


int usb_used_page_num_mem_pool(usb_mem_pool_t mem_pool){
    int header, tail, used_num;
    header = mem_pool->header;
    tail = mem_pool->tail;

    used_num = tail - header;

    if(used_num < 0)
        used_num += MEM_POOL_SIZE;

    return used_num;
}


uintptr_t usb_mem_data_page_phy2vir(uintptr_t phy_addr){
    int header, used_num, cnt;
    uintptr_t vir_addr = 0;

    header = usb_mem_data_pool.header;
    used_num = usb_used_page_num_mem_pool(&usb_mem_data_pool);

    cnt = 0;
    while(cnt < used_num){
        if(usb_mem_data_pool.pages[header].phy_addr == phy_addr){
            vir_addr = usb_mem_data_pool.pages[header].vir_addr;
            break;
        }


        header++;
        
        if(header == MEM_POOL_SIZE - 1)
            header = 0;


        cnt++;
    }

    return vir_addr;
}