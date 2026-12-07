#include <stdlib.h>
#include "aux.h"

struct aux_buffer {
    reading_t items[AUX_N];
    size_t head;    /* index of the next write */
    int count;
};

aux_buffer_t *aux_create(void) {
    aux_buffer_t *b = malloc(sizeof *b);
    if (b == NULL)
        return NULL;
    b->head = 0;
    b->count = 0;
    return b;
}

void aux_destroy(aux_buffer_t *b) {
    if (b == NULL)
        return;
    free(b);
}

int aux_add(aux_buffer_t *b, const reading_t *r) {
    if (b == NULL || r == NULL)
        return -1;
    b->items[b->head] = *r;
    b->head = (b->head + 1) % AUX_N;
    if (b->count < AUX_N)
        b->count++;
    return 0;
}

int aux_get_newest(const aux_buffer_t *b, int i, reading_t *out) {     // Used by unit tests
    if (b == NULL || out == NULL || i < 0 || i >= b->count)
        return -1;
    /* + AUX_N first so the unsigned math never goes below 0 */
    size_t index = (b->head + AUX_N - 1 - (size_t)i) % AUX_N;   // add AUX_N to keep positive
    *out = b->items[index];
    return 0;
}

int aux_count(const aux_buffer_t *b) {     // Used by unit tests
    if (b == NULL)
        return -1;
    return b->count;
}

bool aux_is_full(const aux_buffer_t *b) {     // Used by unit tests
    if (b == NULL)
        return false;
    return b->count == AUX_N;
}
