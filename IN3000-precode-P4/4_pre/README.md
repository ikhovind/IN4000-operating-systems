# Changes to original design
## mbox_try_send()
Interrupt handlers are not allowed to block, therefore the standard implementation of mbox_send does not work for the keyboard interrupt handler putchar(). mbox_try_send provides and alternative that discards the message if the buffer is full.

It does not check whether the mailbox is locked or not because the only other resource that could be accessing it is getchar() which is a consumer instead of a producer and therefore is not in the way when writing another character to the buffer (msgs are written to head and read from tail).

## loadproc()
Our design document stated that create\_process() took the size of the process image as a parameter. This is wrong
as we instead have to pass the size of the process image and the user stack of the process.

## readdir()
Our design document did not specify that the buffer passed as a parameter was to a virtual address
and that we therefore had to buffer the program directory. Our design documents also wrongly
stated that readdir would return the number of bytes read (which would always be 512), instead
it returns a return code, with 0 on success and -1 on error.
