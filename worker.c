#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <string.h>
#include <pthread.h>

#include "chat_server.h"
#include "chat_functions.h"

#include "worker.h"

// Worker thread
void *worker(void *arg) {
    request_context_t *context = arg;

    int registered = update_client_activity(context);

    char *command;
    char *content;

    if (!parse_request(context->clt_rq, &command, &content)) {
        send_message(context->svr_sd, &context->clt_addr,
                     "Error: invalid request format");
    }
    else if (strcmp(command, "ret-ping") == 0) {
        if (*content != '\0') {
            send_message(context->svr_sd, &context->clt_addr,
                         "Usage: ret-ping$"
            );
        }
        else if (!registered) {
            send_message(context->svr_sd, &context->clt_addr,
                         "Error: not in chat"
            );
        }
        else {
            
        }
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