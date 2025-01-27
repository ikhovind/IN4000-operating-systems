
__asm__(".code16gcc");

#include "history.h"
#include "allocator.h"
#include "shell.h"

static unsigned int max_size, cur_size;
static char_t *ll_start;

void history_init(int size){

    max_size = size;
    cur_size = 0;
    ll_start = NULL;
    
}

/*
 * Puts a character into the history buffer. The buffer
 * should be implemented as a FIFO queue.
 *
 * There is only a single consumer and producer, and hence
 * no race conditions, allowing for a very simple
 * implementation without locks.
 */
void history_put(char s){
    if (cur_size == max_size) {
        return;
    }
    if (cur_size == 0) {
        ll_start = kzalloc(sizeof(char_t));
        ll_start->s = s;
    }
    else {
        char_t *last_char = ll_start;
        while (last_char->next != NULL) {
            last_char = last_char->next;
        }

        last_char->next = kzalloc(sizeof(char_t));
        last_char->next->s = s;
        last_char->next->prev = last_char;
    }
    cur_size++;
}

void history_write(void){
    char* buf = kzalloc(cur_size * sizeof(char) + 2);
    char_t *cur_char = ll_start;
    for (int i = 0; i < cur_size; i++) {
        buf[i] = cur_char->s;
        cur_char = cur_char->next;
    }
    buf[cur_size] = '\n';
    buf[cur_size + 1] = '\0';
    write_line(buf);
    kfree(buf);

    while (ll_start != NULL) {
        char_t *next = ll_start->next;
        kfree(ll_start);
        ll_start = next;
    }
    cur_size = 0;
}



