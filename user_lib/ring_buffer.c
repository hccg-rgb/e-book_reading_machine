#include "ring_buffer.h"
#include <stdlib.h>
#include <string.h>

/* init ringbuffer */
int rb_init(RingBuffer* ringbuffer, size_t capacity, size_t elem_size)
{
    if (ringbuffer == NULL || capacity == 0 || elem_size == 0) 
    {
        return -1; // 参数错误
    }
    ringbuffer->capacity = capacity + 1;

    ringbuffer->buf = malloc(ringbuffer->capacity * elem_size);
    if (ringbuffer->buf == NULL)
    {
        return -2;
    }
    ringbuffer->elem_size = elem_size;
    ringbuffer->write = 0;
    ringbuffer->read = 0;

    return 0;
}

void rb_destroy(RingBuffer* RingBuffer) 
{
    if (RingBuffer != NULL && RingBuffer->buf != NULL) 
    {
        free(RingBuffer->buf);
        RingBuffer->buf = NULL;
    }
}

/* judge empty */
int rb_is_empty(RingBuffer* ringbuffer)
{
    return (ringbuffer->read == ringbuffer->write);
}

/* judge full */
int rb_is_full(RingBuffer* ringbuffer)
{
    return ((ringbuffer->write + 1)%ringbuffer->capacity == ringbuffer->read);
}

/* write data */
int rb_write(RingBuffer* ringbuffer, void *data)
{
    if (ringbuffer == NULL || data == NULL || rb_is_full(ringbuffer))
    {
        return -1;
    }
    // 计算写入位置：buf + head * 元素大小
    void* dest = (char*)ringbuffer->buf + ringbuffer->write * ringbuffer->elem_size;
    // 内存拷贝（适配任意类型）
    memcpy(dest, data, ringbuffer->elem_size);
    // 写指针后移（模运算实现环形）
    ringbuffer->write = (ringbuffer->write + 1) % ringbuffer->capacity;

    return 0;
}

/* read data */
int rb_read(RingBuffer* ringbuffer, void *data)
{
    if (ringbuffer == NULL || data == NULL || rb_is_empty(ringbuffer)) {
        return -1;
    }
    // 计算读取位置：buf + tail * 元素大小
    void* src = (char*)ringbuffer->buf + ringbuffer->read * ringbuffer->elem_size;
    // 内存拷贝
    memcpy(data, src, ringbuffer->elem_size);
    // 读指针后移
    ringbuffer->read = (ringbuffer->read + 1) % ringbuffer->capacity;
    
    return 0;
}
