#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <ctype.h>
#include <string.h>
#include <pthread.h>

#include "udp.h"
#include "clients.h"
#include "worker.h"

static int admin_mode;

// Helper Functions
static int parse_request(char *request, char **command, char **content) {
    // Separate out command from content (based on '$' deliminator)
    char *delim = strchr(request, '$');
    if (delim == NULL || delim == request) return 0;

    *delim = '\0';

    *command = request;
    *content = delim + 1;

    // Remove leading spaces before content
    while (**content == ' ') (*content)++;

    return 1;
}

static void send_message(int svr_sd, const struct sockaddr_in *addr, const char *message) {
    int rc = udp_socket_write(
        svr_sd,
        addr,
        message, 
        strlen(message)
    );

    if (rc == -1) {
        perror("sendto() failure");
    }
}

static int valid_name(const char *name) {
    size_t length = strlen(name);

    if (length == 0 || length >= MAX_NAME_LENGTH) {
        return 0;
    }

    for (size_t i = 0; i < length; i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_') return 0;
    }

    return 1;
}

static int is_admin(const request_context_t *context) {
    return ntohs(context->clt_addr.sin_port) == ADMIN_PORT;
}

static int is_connected_admin(const request_context_t *context) {
    return is_admin(context) && (find_client_by_addr(&context->clt_addr) != NULL);
}


// Connection management
static void admit_all_waiting(int svr_sd) {
    waiting_client_t *current = waiting_clients_head;

    while (current != NULL) {
        waiting_client_t *next = current->next;
        struct sockaddr_in addr = current->addr;

        if (add_client(&addr, current->name)) {
            char response[BUFFER_SIZE];

            snprintf(
                response,
                sizeof(response),
                "Hi %s, admin approval has been disabled. "
                "You have successfully joined the chat",
                current->name
            );

            remove_waiting_client(&addr);
            send_message(svr_sd, &addr, response);
        }
        else {
            send_message(svr_sd, &addr,
                "Error: could not connect to chat. "
                "Please send a new connection request"
            );

            remove_waiting_client(&addr);
        }

        current = next;
    }
}

static void conn_without_approval(const request_context_t *context, const char* name) {
    if(!add_client(&context->clt_addr, name)) {
        perror("malloc() failure");

        send_message(context->svr_sd, &context->clt_addr,
                "Error: could not connect to chat");
    }
    else {

        char server_response[BUFFER_SIZE];

        snprintf(server_response, sizeof(server_response),
                "Hi %s, you have successfully joined the chat", name);

        send_message(context->svr_sd, &context->clt_addr, server_response);
    }
}

static void conn_with_approval(const request_context_t *context, const char* name) {
    client_t *admin = find_admin();
    if (admin == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: administrator unavailable"
        );

        return;
    }

    if(!add_waiting_client(&context->clt_addr, name)) {
        perror("malloc() failure");

        send_message(context->svr_sd, &context->clt_addr,
                "Error: could not register join request");
    }

    char admin_approval_request[BUFFER_SIZE];

    snprintf(admin_approval_request, sizeof(admin_approval_request),
            "%s has requested to join the chat. Use 'add$ %s' to approve request", name, name);

    send_message(context->svr_sd, &admin->addr, admin_approval_request);
    
    send_message(context->svr_sd, &context->clt_addr,
                    "Waiting for admin's approval...");
}

static void handle_conn(const request_context_t *context, const char* name) {
    if (!valid_name(name)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: invalid username");
        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    if (find_client_by_addr(&context->clt_addr) != NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: already in chat");
    }
    else if (
        find_client_by_name(name) != NULL ||
        find_waiting_client_by_name(name) != NULL
    ) 
    {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: username already taken");
    }
    else if(is_admin(context) && find_admin() != NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: administrator already connected"
        );
    }
    else if (!admin_mode || is_admin(context)) conn_without_approval(context, name);
    else conn_with_approval(context, name);

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_add(const request_context_t *context, const char *name) {
    if (!is_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: must have admin privileges"
        );

        return;
    }

    if (!valid_name(name)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: invalid username"
        );

        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    waiting_client_t *target = find_waiting_client_by_name(name);

    if (!is_connected_admin(context)) {
        send_message( context->svr_sd, &context->clt_addr,
                     "Error: administrator not connected"
        );
    }
    else if (target == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: no pending request from this user"
        );
    }
    else if (
        find_client_by_name(target->name) != NULL ||
        find_client_by_addr(&target->addr) != NULL
    ) 
    {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: client already joined"
        );
    }
    else {
        struct sockaddr_in target_addr = target->addr;

        if (!add_client(&target_addr, target->name)) {
            perror("malloc() failure");

            send_message(context->svr_sd, &context->clt_addr,
                "Error: could not approve client"
            );
        }
        else {
            remove_waiting_client(&target_addr);

            char client_response[BUFFER_SIZE];
            char admin_response[BUFFER_SIZE];

            snprintf(client_response, sizeof(client_response),
                "Hi %s, your request has been approved. "
                "You have successfully joined the chat",
                name
            );

            snprintf(admin_response, sizeof(admin_response),
                "%s has been approved and added to the chat", name);

            send_message(context->svr_sd, &target_addr, client_response);
            send_message(context->svr_sd, &context->clt_addr, admin_response);
        }
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_disconn(const request_context_t *context) {
    pthread_rwlock_wrlock(&clients_lock);

    int was_admin = is_connected_admin(context);

    if (remove_client(&context->clt_addr)) {
        if (was_admin && admin_mode) {
            admin_mode = 0;
            admit_all_waiting(context->svr_sd);
        }

        send_message(context->svr_sd, &context->clt_addr,
                     "You left the chat. Bye!");
    }
    else if (remove_waiting_client(&context->clt_addr)) {
        send_message(context->svr_sd, &context->clt_addr,
            "Your join request has been cancelled"
        );
    }
    else {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");
    }

    pthread_rwlock_unlock(&clients_lock);
}


// Chat functionality
static void handle_say(const request_context_t *context, const char *message) {
    pthread_rwlock_rdlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);

    if (sender == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");

        pthread_rwlock_unlock(&clients_lock);
        return;
    }

    char server_response[BUFFER_SIZE];

    snprintf(
        server_response, 
        sizeof(server_response),
        "%s: %s", 
        sender->name, message
    );

    client_t *recipient = clients_head;

    while (recipient != NULL) {
        if (!is_muted(recipient, &sender->addr)) {
            send_message(context->svr_sd, &recipient->addr, server_response);
        }

        recipient = recipient->next;
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_sayto(const request_context_t *context, char *content) {
    // Separate out recipient name from message (based on ' ' deliminator)
    char *message = strchr(content, ' ');

    if (message == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Usage: sayto$ recipient message");
        return;
    }

    *message = '\0';
    message++;

    // Remove leading spaces before message
    while (*message == ' ') message++;

    if (*message == '\0') {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: empty message");
        return;
    }

    char *recipient_name = content;

    pthread_rwlock_rdlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);
    client_t *recipient = find_client_by_name(recipient_name);

    if (sender == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");
    }
    else if (recipient == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: recipient not found");
    }
    else if (!is_muted(recipient, &sender->addr)) {
        char response[BUFFER_SIZE];

        snprintf(
            response, 
            sizeof(response),
            "%s: %s", 
            sender->name, message
        );

        send_message(context->svr_sd, &recipient->addr, response);
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_mute(const request_context_t *context, const char *name) {
    pthread_rwlock_wrlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);
    client_t *target = find_client_by_name(name);

    if (sender == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");
    }
    else if (target == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user not found");
    }
    else if (sender == target) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: cannot mute yourself");
    }
    else if (is_muted(sender, &target->addr)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user already muted");
    }
    else if(!add_muted_client(sender, &target->addr)) {
        perror("malloc() failure");

        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user could not be muted");
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_unmute(const request_context_t *context, const char *name) {
    pthread_rwlock_wrlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);
    client_t *target = find_client_by_name(name);

    if (sender == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");
    }
    else if (target == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user not found");
    }
    else if (sender == target) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: cannot unmute yourself");
    }
    else if (!remove_muted_client(sender, &target->addr)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user is not muted");
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_rename(const request_context_t *context, const char *new_name) {
    if (!valid_name(new_name)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: invalid username");
        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);

    client_t *existing_client = find_client_by_name(new_name);
    waiting_client_t *waiting_client = find_waiting_client_by_name(new_name);

    if (
        (existing_client != NULL && existing_client != sender) ||
        waiting_client != NULL
    ) 
    {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: username already taken");
    }
    else {
        client_t *sender = find_client_by_addr(&context->clt_addr);

        if (sender == NULL) {
            send_message(context->svr_sd, &context->clt_addr,
                        "Error: not in chat");
        }
        else {
            snprintf(sender->name, sizeof(sender->name),
                "%s", new_name);

            char server_response[BUFFER_SIZE];

            snprintf(server_response, sizeof(server_response),
                    "You are now known as %s", new_name);

            send_message(context->svr_sd, &context->clt_addr, server_response);
        }
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_kick(const request_context_t *context, const char *name) {
    if (!is_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: must have admin privileges");
        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    client_t *sender = find_client_by_addr(&context->clt_addr);
    client_t *target = find_client_by_name(name);

    if (sender == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: not in chat");
    }
    else if (target == NULL) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: chat user not found");
    }
    else if (ntohs(target->addr.sin_port) == ADMIN_PORT) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: cannot kick admin (you) from chat; please disconnect");
    }
    else {
        struct sockaddr_in target_addr = target->addr;

        char notification[BUFFER_SIZE];
        snprintf(notification, sizeof(notification),
                 "%s has been removed from the chat", target->name);
        
        remove_client(&target_addr);

        send_message(context->svr_sd, &target_addr,
                    "You have been removed from the chat");

        client_t *recipient = clients_head;
        while (recipient != NULL) {
            send_message(context->svr_sd, &recipient->addr, notification);
            recipient = recipient->next;
        }
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_adminon(const request_context_t *context) {
    if (!is_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: must have admin privileges"
        );

        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    if (!is_connected_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: administrator not connected"
        );
    }
    else if (admin_mode) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: admin approval already turned on"
        );
    }
    else {
        admin_mode = 1;

        send_message(context->svr_sd, &context->clt_addr,
                     "Admin approval enabled"
        );
    }

    pthread_rwlock_unlock(&clients_lock);
}

static void handle_adminoff(const request_context_t *context) {
    if (!is_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: must have admin privileges"
        );

        return;
    }

    pthread_rwlock_wrlock(&clients_lock);

    if (!is_connected_admin(context)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: administrator not connected"
        );
    }
    else if (!admin_mode) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: admin approval already turned off"
        );
    }
    else {
        admin_mode = 0;

        send_message(context->svr_sd, &context->clt_addr,
                     "Admin approval disabled"
        );

        admit_all_waiting(context->svr_sd);
    }

    pthread_rwlock_unlock(&clients_lock);
}


// Worker thread
void *worker(void *arg) {
    request_context_t *context = arg;

    char *command;
    char *content;

    if (!parse_request(context->clt_rq, &command, &content)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: invalid request format");
    }
    else if (strcmp(command, "conn") == 0) handle_conn(context, content);
    else if (strcmp(command, "add") == 0) handle_add(context, content);
    else if (strcmp(command, "say") == 0) {
        if (*content == '\0') {
            send_message(context->svr_sd, &context->clt_addr,
                         "Error: empty message");
        }
        else handle_say(context, content);
    }
    else if (strcmp(command, "sayto") == 0) handle_sayto(context, content);
    else if (strcmp(command, "mute") == 0) handle_mute(context, content);
    else if (strcmp(command, "unmute") == 0) handle_unmute(context, content);
    else if (strcmp(command, "rename") == 0) handle_rename(context, content);
    else if (strcmp(command, "disconn") == 0) {
        if (*content != '\0') {
            send_message(context->svr_sd, &context->clt_addr,
                         "Usage: disconn$");
        }
        else handle_disconn(context);
    }
    else if (strcmp(command, "kick") == 0) handle_kick(context, content);
    else if (strcmp(command, "adminon") == 0) {
        if (*content != '\0') {
            send_message(context->svr_sd, &context->clt_addr,
                         "Usage: adminon$");
        }
        else handle_adminon(context);
    }
    else if (strcmp(command, "adminoff") == 0) {
        if (*content != '\0') {
            send_message(context->svr_sd, &context->clt_addr,
                         "Usage: adminoff$");
        }
        else handle_adminoff(context);
    }
    else {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: unknown command");
    }

    free(context);

    return NULL;
}