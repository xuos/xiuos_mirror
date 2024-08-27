/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*************************************************
File name: usb_osal.c
Description: adopt cherry USB to XiZi AIOT.
Others: CherryUSB v0.1.2/CherryUSB/osal/usb_osal_freertos.c for references
                https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/osal/usb_osal_freertos.c

History: 
1. Date: 2024-06-17
Author: AIIT XUOS Lab
Modification: rename the file name, and re-develop all OS abstract layer functions.
*************************************************/

#include "usb_osal.h"
#include "usb_mem.h"
#include "libserial.h"
// #include "syscall.h"
#include "usyscall.h"


usb_osal_thread_t usb_osal_thread_create(const char *name, uint32_t stack_size, uint32_t prio, usb_thread_entry_t entry, void *args){
    long ret;
    char *task_param[] = { args, NULL };
    ret = thread(entry, name, task_param);

    return (usb_osal_thread_t)ret;
}



void usb_osal_thread_delete(usb_osal_thread_t thread){
    long thread_id;
    thread_id = (long)thread;

    kill(thread_id);
}



usb_osal_sem_t usb_osal_sem_create(uint32_t initial_count){
    long sem_id;

    sem_id = semaphore_new(initial_count);

    return (usb_osal_sem_t)sem_id;
}



void usb_osal_sem_delete(usb_osal_sem_t sem){
    long sem_id;
    sem_id = (long)sem;
    semaphore_free(sem_id);
}



int usb_osal_sem_take(usb_osal_sem_t sem, uint32_t timeout){
    long sem_id;
    sem_id = (long)sem;

    if(sem_id < 0)
        return -1;

    semaphore_wait(sem_id);

    return 0;
}



int usb_osal_sem_give(usb_osal_sem_t sem){
    long sem_id;
    sem_id = (long)sem;

    if(sem_id < 0)
        return -1;

    semaphore_signal(sem_id);

    return 0;
}



usb_osal_mutex_t usb_osal_mutex_create(void){
    long mutex_id;

    mutex_id = semaphore_new(1);

    printf("In %s, mutex_id = %d\n", __func__, mutex_id);

    return (usb_osal_mutex_t)mutex_id;
}



void usb_osal_mutex_delete(usb_osal_mutex_t mutex){
    long mutex_id;
    mutex_id = (long)mutex;
    semaphore_free(mutex_id);
}



int usb_osal_mutex_take(usb_osal_mutex_t mutex){
    long mutex_id;
    mutex_id = (long)mutex;

    if(mutex_id < 0)
        return -1;

    semaphore_wait(mutex_id);

    return 0;
}



int usb_osal_mutex_give(usb_osal_mutex_t mutex){
    long mutex_id;
    mutex_id = (long)mutex;

    if(mutex_id < 0)
        return -1;

    semaphore_signal(mutex_id);


    return 0;
}



osal_msg_queue_t osal_mq_create(const char *name,
                     size_t   msg_size,
                     size_t   max_msgs,
                     uint8_t  flag){
    osal_msg_queue_t mq;
    size_t buf_size;
    
/* Unused now */
//    (void *)name;
//    (void *)flag;


    if(msg_size <= 0 || max_msgs <=0)
        return NULL;

    mq = usb_malloc(sizeof(struct osal_msg_queue));

    if(mq == NULL)
        return NULL;

    buf_size = (sizeof(struct osal_mq_msg_header) + msg_size) * max_msgs;

    if(buf_size > MAX_MSG_QUEUE_BUF_SIZE){
        usb_free(mq);
        return NULL;
    }

    memset(mq, 0, sizeof(struct osal_msg_queue));

    mq->data = usb_malloc(buf_size);

    if(mq->data == NULL){
        usb_free(mq);
        return NULL;
    }

    mq->mutex = usb_osal_mutex_create();

    if(mq->mutex == NULL){
        usb_free(mq->data);
        usb_free(mq);
        return NULL;
    }

    mq->msg_size = msg_size;
    mq->max_msgs = max_msgs;

    printf("In %s, msg_size = %d, max_msgs = %d\n", __func__, msg_size, max_msgs);

    return mq;
}



void osal_mq_delete(osal_msg_queue_t mq){
    long mutex_id;
    if(mq == NULL)
        return;

    if(mq->data)
        usb_free(mq->data);

    mutex_id = (long)(mq->mutex);
    if(mutex_id > 0)
        usb_osal_mutex_delete(mq->mutex);

    usb_free(mq);
}



int osal_mq_send(osal_msg_queue_t mq, 
                void *msg,
                size_t msg_len,
                uint32_t timeout){
    uint16_t header, tail, tail_nxt;
    long mutex_id;
    osal_mq_msg_header_t msg_tail;
    uint8_t *msg_buf;

    if(mq == NULL || msg == NULL || msg_len == 0)
        return -1;

    if(msg_len > mq->msg_size)
        return -1;

    mutex_id = (long)(mq->mutex);
    if(mutex_id <= 0)
        return -1;

    usb_osal_sem_take(mq->mutex, timeout);


    tail = mq->tail;
    header = mq->header;

    printf("In %s, tail = %d, header = %d\n", __func__, tail, header);
    /* message queue is full. */
    tail_nxt = (tail + 1) > mq->max_msgs ? (tail + 1 - mq->max_msgs):(tail + 1);
    if(tail_nxt == header){
        usb_osal_sem_give(mq->mutex);
        return 0;
    }

    msg_tail = (osal_mq_msg_header_t)(mq->data + (sizeof(struct osal_mq_msg_header) + mq->msg_size) * header);
    msg_buf = (uint8_t *)(msg_tail + 1);

    msg_tail->len = msg_len;
    memcpy(msg_buf, msg, msg_len);
    usb_osal_sem_give(mq->mutex);

    return msg_len;
}



int __osal_mq_recv(osal_msg_queue_t mq, 
                void *msg,
                size_t msg_len,
                uint32_t timeout){
    uint16_t header, tail;
    long mutex_id;
    osal_mq_msg_header_t msg_header;
    uint8_t *msg_buf;
    size_t copy_len;

    if(mq == NULL || msg == NULL || msg_len == 0)
        return -1;

    if(msg_len > mq->msg_size)
        return -1;

    mutex_id = (long)(mq->mutex);
    if(mutex_id <= 0)
        return -1;

    usb_osal_sem_take(mq->mutex, timeout);

    header = mq->header;
    tail = mq->tail;

/* message queue is empty. */
    if(header == tail){
        usb_osal_sem_give(mq->mutex);
        return 0;
    }

    printf("In %s, tail = %d, header = %d\n", __func__, tail, header);

    msg_header = (osal_mq_msg_header_t)(mq->data + (sizeof(struct osal_mq_msg_header) + mq->msg_size) * header);
    msg_buf = (uint8_t *)(msg_header + 1);
    copy_len = (msg_header->len > msg_len ? msg_len : msg_header->len);
    
    memcpy(msg, msg_buf, copy_len);

    header++;
    mq->header = (header > mq->max_msgs) ? (header - mq->max_msgs) : (header);
    usb_osal_sem_give(mq->mutex);

    return copy_len;
}

int osal_mq_recv(osal_msg_queue_t mq, 
                void *msg,
                size_t msg_len,
                uint32_t timeout){
    int ret = 0;
    int sleep_time = timeout;
    int for_ever = 0;

    if(sleep_time == 0)
        for_ever = 1;

    do{
        ret =  __osal_mq_recv(mq, msg, msg_len, timeout);

        if(ret == 0){
            if(sleep_time > 0 || for_ever == 1){
                usb_osal_msleep(10);

                if(for_ever == 0)
                    sleep_time -= 10;
            }else{
                break;
            }
        }

    }while(ret == 0);

    return ret;
}


usb_osal_mq_t usb_osal_mq_create(uint32_t max_msgs){
    osal_msg_queue_t mq;
    mq = osal_mq_create("usb_mq", sizeof(uintptr_t *), max_msgs, 0);
    return (usb_osal_mq_t)mq;
}



void usb_osal_mq_delete(usb_osal_mq_t mq){
    osal_msg_queue_t osal_mq;
    osal_mq = (osal_msg_queue_t)mq;

    if(osal_mq != NULL)
        osal_mq_delete(osal_mq);
}



int usb_osal_mq_recv(usb_osal_mq_t mq, uintptr_t *addr, uint32_t timeout){
    return osal_mq_recv((osal_msg_queue_t)mq, addr, sizeof(uintptr_t *), timeout);
}



int usb_osal_mq_send(usb_osal_mq_t mq, uintptr_t addr){
    return osal_mq_send((osal_msg_queue_t)mq, &addr, sizeof(uintptr_t *), 0);
}



size_t usb_osal_enter_critical_section(void){
    return 0;
}



void usb_osal_leave_critical_section(size_t flag){
    
}


void usb_osal_msleep(uint32_t delay){
    if(delay > 0){
        sleep(delay);
    }
}


void usb_assert(const char *filename, int linenum){
    printf("%s, %d\n", filename, linenum);
    exit(-1);
}