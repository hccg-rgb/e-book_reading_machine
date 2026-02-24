#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

#include <stddef.h>

typedef struct {
    void *buf;
    int write, read;
    size_t capacity;
    size_t elem_size;
} RingBuffer;

int rb_init(RingBuffer* ringbuffer, size_t capacity, size_t elem_size);
void rb_destroy(RingBuffer* RingBuffer);
int rb_is_empty(RingBuffer* ringbuffer);
int rb_is_full(RingBuffer* ringbuffer);
int rb_write(RingBuffer* ringbuffer, void *data);
int rb_read(RingBuffer* ringbuffer, void *data);

#endif /* __RING_BUFFER_H__ */
