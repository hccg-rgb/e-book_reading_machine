#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>

#include "ring_buffer.h"
#include "input_manager.h"

#define CAPACITY 20

Input_Opr *pinput_first_opr = NULL;
RingBuffer g_ringbuf;
static pthread_mutex_t g_tMutex  = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_tConVar = PTHREAD_COND_INITIALIZER;

/* register devices */
void input_dev_register(void)
{
    netinp_register();
    tchscr_register();
}

int input_dev_linklist(Input_Opr *pinput_opr)
{
    pinput_opr->pNext = pinput_first_opr;
    pinput_first_opr = pinput_opr;

    return 0;
}

/* get input event */
void *input_rev_thread_event(void *pinput_opr)
{
    Input_Event input_event;
	int ret;

    printf("%s thread has created!\n", ((Input_Opr *)pinput_opr)->name);
	/* 2. 主线程读取标准输入, 发给"接收线程" */
    while (1)
    {
        ret = ((Input_Opr *)pinput_opr)->get_input_event(&input_event);
        if (ret == 0)
        {
            pthread_mutex_lock(&g_tMutex);
            /* save message */
            rb_write(&g_ringbuf, &input_event);
            /* awake asleep thread */
            pthread_cond_signal(&g_tConVar);
		    pthread_mutex_unlock(&g_tMutex);
        }
    }
    
	return NULL;
}


/* init devices */
int input_init_dev(void)
{
    pthread_t tid;
    int ret;
    Input_Opr *pTemp = pinput_first_opr;
    rb_init(&g_ringbuf, CAPACITY, sizeof(Input_Event));

    while (pTemp)
    {
        ret = pTemp->device_init();
        if (ret == 0)
        {
            ret = pthread_create(&tid, NULL, input_rev_thread_event, pTemp);
            if (ret)
            {
                printf("pthread_create err!\n");
                return -1;
            }
            pTemp = pTemp->pNext;
        }
        else
        {
            printf("input device init failed!\n");

            return -1;
        }
    }
    
    return 0;
}

int input_get_event(Input_Event *input_event)
{
    int ret;
    pthread_mutex_lock(&g_tMutex);

    if(rb_read(&g_ringbuf, input_event) == 0)
    {
        pthread_mutex_unlock(&g_tMutex);

        return 0;
    }
    else
    {
        pthread_cond_wait(&g_tConVar, &g_tMutex);
        if (rb_read(&g_ringbuf, input_event) == 0)
        {
            ret = 0;
        }
        else
        {
            ret = -1;
        }
        pthread_mutex_unlock(&g_tMutex);
    }
    return ret;
}
