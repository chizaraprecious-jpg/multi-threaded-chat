#ifndef CHAT_SERVER_H
#define CHAT_SERVER_H

#include "udp.h"

typedef struct {
    int svr_sd; 
    struct sockaddr_in clt_addr;
    char clt_rq[BUFFER_SIZE];
} request_context_t;

#endif