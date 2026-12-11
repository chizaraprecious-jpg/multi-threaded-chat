#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <string.h>
#include <stddef.h>

#include "activity.h"

#include "clients.h"

client_t *clients_head = NULL;
waiting_client_t *waiting_clients_head = NULL;

pthread_rwlock_t clients_lock = PTHREAD_RWLOCK_INITIALIZER;


// Client linked list helper functions
int address_match(const struct sockaddr_in *addr1, const struct sockaddr_in *addr2) {
    return (addr1->sin_addr.s_addr == addr2->sin_addr.s_addr) && (addr1->sin_port == addr2->sin_port);
}

client_t *find_client_by_addr(const struct sockaddr_in *client_addr) {
    client_t *tmp = clients_head;

    while (tmp != NULL) {
        if (address_match(client_addr, &tmp->addr)) return tmp;
        tmp = tmp->next;
    }

    return NULL;
}

client_t *find_client_by_name(const char* client_name) {
    client_t *tmp = clients_head;

    while (tmp != NULL) {
        if (strcmp(client_name, tmp->name) == 0) return tmp;
        tmp = tmp->next;
    }

    return NULL;
}

int add_muted_client(client_t *client, const struct sockaddr_in *addr_to_mute) {
    muted_client_t *tmp = malloc(sizeof(muted_client_t));
    if (tmp == NULL) return 0;

    tmp->addr = *addr_to_mute;
    tmp->next = client->muted_clients;
    client->muted_clients = tmp;

    return 1;
}

int remove_muted_client(client_t *client, const struct sockaddr_in *muted_addr) {
    muted_client_t **current = &client->muted_clients;

    while (*current != NULL) {

        if (address_match(&(*current)->addr, muted_addr)) {
            muted_client_t *to_remove = *current;

            // dereference current to directly update the pointer
            // that previously pointed at the node being removed
            *current = to_remove->next;
            free(to_remove);

            return 1;
        }

        // current traverses the pointers to nodes
        // rather than the nodes themselves
        current = &(*current)->next;
    }

    return 0;
}

void remove_all_muted_clients(client_t *client) {
    muted_client_t *tmp, *current;
    tmp = client->muted_clients;

    while (tmp != NULL) {
        current = tmp;
        tmp = tmp->next;
        free(current);
    }

    client->muted_clients = NULL;
}

int is_muted(const client_t *client, const struct sockaddr_in *addr) {
    muted_client_t *tmp;
    tmp = client->muted_clients;

    while (tmp != NULL) {
        if (address_match(&tmp->addr, addr)) return 1;
        tmp = tmp->next;
    }

    return 0;
}

int add_client(const struct sockaddr_in *addr, const char* name) {
    client_t *tmp = malloc(sizeof(client_t));
    if (tmp == NULL) return 0;

    tmp->addr = *addr;
    tmp->muted_clients = NULL;

    if (!activity_heap_insert(tmp)) {
        free(tmp);
        return 0;
    }

    snprintf(tmp->name, MAX_NAME_LENGTH, "%s", name);
    tmp->next = clients_head;

    clients_head = tmp;

    return 1;
}

int remove_client(const struct sockaddr_in *addr) {
    client_t **current = &clients_head;

    while (*current != NULL) {

        if (address_match(&(*current)->addr, addr)) {
            client_t *to_remove = *current;
            *current = to_remove->next;

            client_t *remaining_client = clients_head;
            while (remaining_client != NULL) {
                remove_muted_client(remaining_client, addr);
                remaining_client = remaining_client->next;
            }

            remove_all_muted_clients(to_remove);
            activity_remove(to_remove);
            free(to_remove);

            return 1;
        }

        current = &(*current)->next;
    }

    return 0;
}


// Admin approval helper functions
client_t *find_admin(void) {
    client_t *tmp = clients_head;

    while (tmp != NULL) {
        if (ntohs(tmp->addr.sin_port) == ADMIN_PORT) return tmp;
        tmp = tmp->next;
    }

    return NULL;
}


waiting_client_t *find_waiting_client_by_addr(const struct sockaddr_in *addr) {
    waiting_client_t *tmp = waiting_clients_head;

    while (tmp != NULL) {
        if (address_match(addr, &tmp->addr)) return tmp;
        tmp = tmp->next;
    }

    return NULL;
}


waiting_client_t *find_waiting_client_by_name(const char *name) {
    waiting_client_t *tmp = waiting_clients_head;

    while (tmp != NULL) {
        if (strcmp(name, tmp->name) == 0) return tmp;
        tmp = tmp->next;
    }

    return NULL;
}


int add_waiting_client(const struct sockaddr_in *addr, const char *name) {
    waiting_client_t *tmp = malloc(sizeof(*tmp));
    if (tmp == NULL) return 0;

    tmp->addr = *addr;
    snprintf(tmp->name, sizeof(tmp->name), "%s", name);
    tmp->next = waiting_clients_head;

    waiting_clients_head = tmp;
    return 1;
}


int remove_waiting_client(const struct sockaddr_in *addr) {
    waiting_client_t **current = &waiting_clients_head;

    while (*current != NULL) {
        if (address_match(&(*current)->addr, addr)) {
            waiting_client_t *to_remove = *current;
            *current = to_remove->next;

            free(to_remove);
            return 1;
        }

        current = &(*current)->next;
    }

    return 0;
}