#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <netinet/in.h>

#include "activity.h"

#define INITIAL_HEAP_CAPACITY 16

static client_t **heap = NULL;

static size_t heap_size = 0;
static size_t heap_capacity = 0;


// Time
uint64_t current_time_ms(void) {
    struct timespec time_stamp;

    if (clock_gettime(CLOCK_MONOTONIC, &time_stamp) == -1) {
        perror("clock_gettime() failure");
        abort();
    }

    return (uint64_t)time_stamp.tv_sec*1000ULL + (uint64_t)time_stamp.tv_nsec/1000000ULL;
}


// Heap helper functions
static size_t parent(size_t i) {return (i - 1) / 2;}

static size_t left_child(size_t i) {return 2*i + 1;}

static size_t right_child(size_t i) {return 2*i + 2;}

static void heap_swap(size_t i, size_t j) {
    client_t *tmp = heap[i];

    heap[i] = heap[j];
    heap[j] = tmp;

    heap[i]->heap_index = i;
    heap[j]->heap_index = j;
}

static void bubble_up(size_t i) {
    while (i > 0) {
        size_t p = parent(i);

        if (heap[p]->deadline <= heap[i]->deadline) break;

        heap_swap(i, p);

        i = p;
    }
}

static void bubble_down(size_t i) {
    while (1) {
        size_t smallest = i;
        size_t left = left_child(i);
        size_t right = right_child(i);

        if (
            left < heap_size && 
            heap[left]->deadline < heap[smallest]->deadline
        ) smallest = left;

        if (
            right < heap_size &&
            heap[right]->deadline < heap[smallest]->deadline
        ) smallest = right;

        if (smallest == i) break;

        heap_swap(i, smallest);
        i = smallest;
    }
}

static void heap_reorder(size_t i) {
    if (
        i > 0 &&
        heap[i]->deadline < heap[parent(i)]->deadline
    ) bubble_up(i);

    else bubble_down(i);
}

static int ensure_capacity(void) {
    if (heap_size < heap_capacity) return 1;

    size_t new_capacity;

    if (heap_capacity == 0) new_capacity = INITIAL_HEAP_CAPACITY;
    else new_capacity = heap_capacity * 2;

    client_t **tmp = realloc(heap, new_capacity*sizeof(*heap));
    if (tmp == NULL) return 0;

    heap = tmp;
    heap_capacity = new_capacity;

    return 1;
}

int activity_heap_insert(client_t *client) {
    if (!ensure_capacity()) return 0;

    client->last_active = current_time_ms();

    client->deadline = client->last_active + INACTIVITY_THRESHOLD_MS;
    client->activity_state = CLIENT_ACTIVE;
    client->heap_index = heap_size;

    heap[heap_size] = client;
    heap_size++;

    bubble_up(client->heap_index);

    return 1;
}

void activity_remove(client_t *client) {
    size_t i = client->heap_index;

    if (i >= heap_size || heap[i] != client) return;

    size_t last = heap_size - 1;
    heap_swap(i, last);

    heap_size--;
    heap[heap_size] = NULL;

    client->heap_index = SIZE_MAX;

    if (i < heap_size) heap_reorder(i);
}

client_t *earliest_deadline(void) {
    if (heap_size == 0) return NULL;
    return heap[0];
}

void activity_update(client_t *client) {
    client->last_active = current_time_ms();
    client->deadline = client->last_active + INACTIVITY_THRESHOLD_MS;
    client->activity_state = CLIENT_ACTIVE;

    heap_reorder(client->heap_index);
}

void mark_as_pinged(client_t *client) {
    client->activity_state = CLIENT_AWAITING_PING;
    client->deadline = current_time_ms() + PING_TIMEOUT_MS;
    heap_reorder(client->heap_index);
}