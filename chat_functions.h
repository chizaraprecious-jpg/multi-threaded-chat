#ifndef CHAT_FUNCTIONS_H
#define CHAT_FUNCTIONS_H

#include "chat_server.h"

// Helper Functions
int parse_request(char *request, char **command, char **content);

void send_message(int svr_sd, const struct sockaddr_in *addr, const char *message);

int valid_name(const char *name);

int is_admin(const request_context_t *context);

int is_connected_admin(const request_context_t *context);

int update_client_activity(const request_context_t *context);



// Connection management
void remove_inactive_client(int svr_sd, const struct sockaddr_in *addr);

void admit_all_waiting(int svr_sd);

void conn_without_approval(const request_context_t *context, const char* name);

void conn_with_approval(const request_context_t *context, const char* name);

void handle_conn(const request_context_t *context, const char* name);

void handle_add(const request_context_t *context, const char *name);

void handle_disconn(const request_context_t *context);



// Chat functionality
void handle_say(const request_context_t *context, const char *message);

void handle_sayto(const request_context_t *context, char *content);

void handle_mute(const request_context_t *context, const char *name);

void handle_unmute(const request_context_t *context, const char *name);

void handle_rename(const request_context_t *context, const char *new_name);

void handle_kick(const request_context_t *context, const char *name);

void handle_adminon(const request_context_t *context);

void handle_adminoff(const request_context_t *context);

#endif