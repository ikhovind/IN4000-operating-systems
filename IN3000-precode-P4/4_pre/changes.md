# Changes to original design
## mbox_try_send()
Interrupt handlers are not allowed to block, therefore the standard implementation of mbox_send does not work for the keyboard interrupt handler putchar(). mbox_try_send provides and alternative that discards the message if the buffer is full.

It does not check whether the mailbox is locked or not because the only other resource that could be accessing it is getchar() which is a consumer instead of a producer and therefore is not in the way when writing another character to the buffer (msgs are written to head and read from tail).