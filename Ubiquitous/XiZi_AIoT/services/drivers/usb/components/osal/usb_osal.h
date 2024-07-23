/*
 * Copyright (c) 2022, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */


 /*************************************************
File name: usb_osal.h
Description: support OS abstract layer
Others: take CherryUSB v0.1.2/CherryUSB/osal/usb_osal.h for references
                https://github.com/cherry-embedded/CherryUSB/blob/v0.10.2/osal/usb_osal.h
History: 
1. Date: 2024-06-13
Author: AIIT XUOS Lab
Modification: introduce message queue mechanism.
*************************************************/
#ifndef USB_OSAL_H_
#define USB_OSAL_H_

#include <stdint.h>
#include <string.h>
#include "usb_config.h"

#define USB_OSAL_WAITING_FOREVER (0xFFFFFFFFU)

typedef void *usb_osal_thread_t;
typedef void *usb_osal_sem_t;
typedef void *usb_osal_mutex_t;
typedef void *usb_osal_mq_t;
typedef void (*usb_thread_entry_t)(void *argument);

usb_osal_thread_t usb_osal_thread_create(const char *name, uint32_t stack_size, uint32_t prio, usb_thread_entry_t entry, void *args);
void usb_osal_thread_delete(usb_osal_thread_t thread);

usb_osal_sem_t usb_osal_sem_create(uint32_t initial_count);
void usb_osal_sem_delete(usb_osal_sem_t sem);
int usb_osal_sem_take(usb_osal_sem_t sem, uint32_t timeout);
int usb_osal_sem_give(usb_osal_sem_t sem);

usb_osal_mutex_t usb_osal_mutex_create(void);
void usb_osal_mutex_delete(usb_osal_mutex_t mutex);
int usb_osal_mutex_take(usb_osal_mutex_t mutex);
int usb_osal_mutex_give(usb_osal_mutex_t mutex);

usb_osal_mq_t usb_osal_mq_create(uint32_t max_msgs);
void usb_osal_mq_delete(usb_osal_mq_t mq);
int usb_osal_mq_send(usb_osal_mq_t mq, uintptr_t addr);
int usb_osal_mq_recv(usb_osal_mq_t mq, uintptr_t *addr, uint32_t timeout);

size_t usb_osal_enter_critical_section(void);
void usb_osal_leave_critical_section(size_t flag);

void usb_osal_msleep(uint32_t delay);


/* 
 * Defination of the Message queue.
 */

#define MAX_MSG_QUEUE_BUF_SIZE 65535

struct osal_msg_queue{
    uint16_t            msg_size;
    uint16_t            max_msgs;
    uint16_t            cur;
    uint16_t            header;
    uint16_t            tail;
    void                *msg_queue_head;
    void                *msg_queue_tail;
    usb_osal_mutex_t    *mutex;
    uint8_t             *data;
};

typedef struct osal_msg_queue *osal_msg_queue_t;

struct osal_mq_msg_header{
    uint16_t len;
};

typedef struct osal_mq_msg_header *osal_mq_msg_header_t;

osal_msg_queue_t osal_mq_create(const char *name,
                     size_t   msg_size,
                     size_t   max_msgs,
                     uint8_t  flag);

void osal_mq_delete(osal_msg_queue_t mq);

int osal_mq_send(osal_msg_queue_t mq, 
                void *msg,
                size_t msg_len,
                uint32_t timeout);

int osal_mq_recv(osal_msg_queue_t mq, 
                void *msg,
                size_t msg_len,
                uint32_t timeout);

#endif
