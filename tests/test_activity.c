#include <assert.h>
#include <stdio.h>
#include <netinet/in.h>

#include "clients.h"
#include "activity.h"

int main(void) {
    client_t a = {0};
    client_t b = {0};
    client_t c = {0};

    // Empty heap
    assert(earliest_deadline() == NULL);

    // Insert clients
    assert(activity_heap_insert(&a));
    assert(activity_heap_insert(&b));
    assert(activity_heap_insert(&c));

    assert(earliest_deadline() != NULL);

    // Equal or increasing initial deadlines
    assert(earliest_deadline() == &a);

    // Shorter ping deadline should move c to root
    mark_as_pinged(&c);

    assert(earliest_deadline() == &c);
    assert(c.activity_state == CLIENT_AWAITING_PING);
    assert(c.heap_index == 0);

    // Response restores active state
    activity_update(&c);

    assert(c.activity_state == CLIENT_ACTIVE);

    // Remove arbitrary client
    activity_remove(&b);

    assert(b.heap_index == SIZE_MAX);

    // Remove current root
    client_t *root = earliest_deadline();

    activity_remove(root);

    assert(earliest_deadline() != root);

    // Remove final client
    activity_remove(earliest_deadline());

    assert(earliest_deadline() == NULL);

    printf(" ----- All activity tests passed -----\n\n\n");

    return 0;
}