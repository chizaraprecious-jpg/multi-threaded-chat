#ifndef HISTORY_H
#define HISTORY_H

#include "udp.h"

#define HISTORY_CAPACITY 15


void add_history(const char *message);

size_t get_history(char recents[HISTORY_CAPACITY][BUFFER_SIZE]);

#endif