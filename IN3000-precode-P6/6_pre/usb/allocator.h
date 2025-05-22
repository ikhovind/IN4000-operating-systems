#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#if !defined(USB_ALLOC_START) || !defined(USB_ALLOC_STOP)
#error USB_ALLOC_START and USB_ALLOC_STOP must be defined!
#endif

void *kzalloc(int size);
void *kzalloc_align(int size, int alignment);
void kfree(void *elem);

void alloc_report_usage(int *free_mem, int *alloc_mem);

void allocator_init();

#endif
