#ifndef ACTIVITY_H
#define ACTIVITY_H

#include <stdint.h>

#include "clients.h"


// Testing configuration (milliseconds)
#define INACTIVITY_THRESHOLD_MS 300000ULL // 5 minutes
#define PING_TIMEOUT_MS          60000ULL // 1 minute
#define MONITOR_INTERVAL_MS      1000ULL // 1 second

// Timestamp management
uint64_t current_time_ms(void);



// Heap management
int activity_heap_insert(client_t *client);

void activity_remove(client_t *client);

client_t *earliest_deadline(void);



// Activity management
void activity_update(client_t *client);

void mark_as_pinged(client_t *client);

#endif