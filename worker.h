#ifndef WORKER_H
#define WORKER_H

typedef struct {
    int svr_sd; 
    struct sockaddr_in clt_addr;
    char clt_rq[BUFFER_SIZE];
} request_context_t;

// Server worker thread
void *worker(void *arg);

#endif