#include <stdio.h>
#include <pthread.h>
#include <stddef.h>

#include "udp.h"
#include "history.h"

typedef struct {
    char messages[HISTORY_CAPACITY][BUFFER_SIZE];
    size_t next;
    size_t count;
} history_t;


static history_t history = {0};

static pthread_mutex_t history_lock = PTHREAD_MUTEX_INITIALIZER;


void add_history(const char *message) {
    pthread_mutex_lock(&history_lock);

    snprintf(history.messages[history.next], BUFFER_SIZE,
        "%s", message);

    history.next = (history.next + 1) % HISTORY_CAPACITY;

    if (history.count < HISTORY_CAPACITY) {
        history.count++;
    }

    pthread_mutex_unlock(&history_lock);
}


size_t get_history(char recents[HISTORY_CAPACITY][BUFFER_SIZE]) {
    pthread_mutex_lock(&history_lock);

    size_t count = history.count;

    size_t oldest = (history.next + HISTORY_CAPACITY - count) % HISTORY_CAPACITY;

    for (size_t i = 0; i < count; i++) {
        size_t index = (oldest + i) % HISTORY_CAPACITY;

        snprintf(recents[i], BUFFER_SIZE, "%s", history.messages[index]);
    }

    pthread_mutex_unlock(&history_lock);

    return count;
}