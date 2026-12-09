#include "ringbuffer.h"
#include <math.h>
#include <string.h>

void init(ringbuffer *rb) {
    rb->read = 0;
    rb->write = 0;
    pthread_mutex_init(&rb->mutex, NULL);
}

void destroy_rb(ringbuffer *rb) {
    pthread_mutex_destroy(&rb->mutex);
    rb->read = 0;
    rb->write = 0;
}

uint write_to(ringbuffer *rb, char *src, size_t sz) {
    pthread_mutex_lock(&rb->mutex);
    uint len = ring_len - (rb->write - rb->read);
    len = sz < len? sz : len;

    for (uint i = 0; i < len; ++i) {
        rb->data[(rb->write + i) & (ring_len - 1)] = src[i];
    }

    rb->write += len;

    pthread_mutex_unlock(&rb->mutex);

    if (rb->write - rb->read >= sz)
        sem_post(&semi);

    return len;
}

uint read_from(ringbuffer *rb, char *dest, size_t sz) {
    pthread_mutex_lock(&rb->mutex);
    uint len = rb->write - rb->read >= sz? sz : rb->write - rb->read;

    for (uint i = 0; i < len; ++i) {
        dest[i] = rb->data[(rb->read + i) & (ring_len - 1)];
    }

    rb->read += len;
    pthread_mutex_unlock(&rb->mutex);
    return len;
}