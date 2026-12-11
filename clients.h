#ifndef CLIENTS_H
#define CLIENTS_H

#define MAX_NAME_LENGTH 32
#define ADMIN_PORT 6666

typedef struct muted_client {
    struct sockaddr_in addr;
    struct muted_client *next;
} muted_client_t;

typedef enum {
    CLIENT_ACTIVE,
    CLIENT_AWAITING_PING
} activity_state_t;

typedef struct client {
    struct sockaddr_in addr;
    char name[MAX_NAME_LENGTH];
    muted_client_t *muted_clients;

    uint64_t last_active;
    uint64_t deadline;
    activity_state_t activity_state;
    size_t heap_index;
    
    struct client *next;
} client_t;

typedef struct waiting_client {
    struct sockaddr_in addr;
    char name[MAX_NAME_LENGTH];
    struct waiting_client *next;
} waiting_client_t;

extern client_t *clients_head;
extern waiting_client_t *waiting_clients_head;

// Linked list helper functions
int address_match(const struct sockaddr_in *addr1, const struct sockaddr_in *addr2);

client_t *find_client_by_addr(const struct sockaddr_in *addr);

client_t *find_client_by_name(const char* name);

int add_muted_client(client_t *client, const struct sockaddr_in *addr_to_mute);

int remove_muted_client(client_t *client, const struct sockaddr_in *muted_addr);

void remove_all_muted_clients(client_t *client);

int is_muted(const client_t *client, const struct sockaddr_in *addr);

int add_client(const struct sockaddr_in *addr, const char* name);

int remove_client(const struct sockaddr_in *addr);


// Admin approval helper functions
client_t *find_admin(void);

waiting_client_t *find_waiting_client_by_addr(const struct sockaddr_in *addr);

waiting_client_t *find_waiting_client_by_name(const char *name);

int add_waiting_client(const struct sockaddr_in *addr, const char *name);

int remove_waiting_client(const struct sockaddr_in *addr);


// Synchronisation
extern pthread_rwlock_t clients_lock;

#endif