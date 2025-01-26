
__asm__(".code16gcc");

#include "history.h"
#include "allocator.h"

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
        allocator_init();
        ll_start = kzalloc(sizeof(char_t));
    }
    char_t *last_char = ll_start;
    for (int i = 0; i < cur_size; i++) {
        last_char = last_char->next;
    }

    char_t *new_char = kzalloc(sizeof(char_t));
    new_char->s = s;
    new_char->prev = last_char;
    last_char->next = new_char;
}

void history_write(void){
    for (int i = 0; i < cur_size; i++) {
        char_t *cur_char = ll_start;
        ll_start = ll_start->next;
        write_char(cur_char->s);
        kfree(cur_char);
    }
    cur_size = 0;
}



