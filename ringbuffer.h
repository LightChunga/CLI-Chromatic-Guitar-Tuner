#ifndef ring
#define ring

#include <stdatomic.h>
#include <stddef.h>
#include <pthread.h>
#include <semaphore.h>

#define ring_len 65536

typedef unsigned int uint;
typedef unsigned short ushort;

typedef struct {
    char data[ring_len];
    uint read;
    uint write;
    pthread_mutex_t mutex;
} ringbuffer;

extern sem_t semi;
void init(ringbuffer *rb);
uint write_to(ringbuffer *rb, char *src, size_t sz);
uint read_from(ringbuffer *rb, char* dest, size_t sz);
void destroy_rb(ringbuffer *rb);
uint append_from(ringbuffer *rb, char *dest, uint rem, size_t sz);

#endif