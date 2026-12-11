#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "history.h"

int main(void) {
    char recents[HISTORY_CAPACITY][BUFFER_SIZE];

    // Test 1: Initially empty
    assert(get_history(recents) == 0);


    // Test 2: Partially filled buffer
    add_history("Message 1");
    add_history("Message 2");

    assert(get_history(recents) == 2);

    assert(strcmp(recents[0], "Message 1") == 0);
    assert(strcmp(recents[1], "Message 2") == 0);


    // Test 3: Exactly full buffer
    for (int i = 3; i <= 15; i++) {
        char message[BUFFER_SIZE];

        snprintf(message, sizeof(message),
                 "Message %d", i);

        add_history(message);
    }

    assert(get_history(recents) == 15);

    assert(strcmp(recents[0], "Message 1") == 0);
    assert(strcmp(recents[14], "Message 15") == 0);


    // Test 4: First overwrite
    add_history("Message 16");

    assert(get_history(recents) == 15);

    assert(strcmp(recents[0], "Message 2") == 0);
    assert(strcmp(recents[14], "Message 16") == 0);


    // Test 5: Multiple wraparounds
    for (int i = 17; i <= 50; i++) {
        char message[BUFFER_SIZE];

        snprintf(message, sizeof(message),
                 "Message %d", i);

        add_history(message);
    }

    assert(get_history(recents) == 15);

    for (int i = 0; i < 15; i++) {
        char expected[BUFFER_SIZE];

        snprintf(expected, sizeof(expected),
                 "Message %d", i + 36);

        assert(strcmp(recents[i], expected) == 0);
    }

    printf("\n\n ----- All history tests passed -----\n");

    return 0;
}