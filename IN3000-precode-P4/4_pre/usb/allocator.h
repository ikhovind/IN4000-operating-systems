#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#define KERNEL_ALLOC_START 0x030000     /* Mem page top value    */
#define KERNEL_ALLOC_STOP  0x050000

void *kzalloc(int size);
void *kzalloc_align(int size, int alignment);
void kfree(void *elem);

void alloc_report_usage(int *free_mem, int *alloc_mem);

void allocator_init();

#endif
