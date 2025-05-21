# Pageable Pages
We have set the amount of pageable pages to *33*. This enables swapping but still allows for enough space for all the pages that need to be pinned.
If swapping occurs "No free page when fetching" is being printed in serial.out.

Every process needs their page directory, a page table for the code, stack page table and stack pages pinned (5*(1+1+1+2)=25).
In addition to that the kernel has a pinned directory and one pinned page table for the content of the kernel space (1+1=2).
Testing has shown that the total amount of pinned pages is in between 27 and 28. This variation is due to our handling of synchronizing the paging structures, as mentioned [below](#syncronization-of-paging-structures).


# Changes from the design document
## Index in page_status_table
Calculating the index of a physical page in the status table does absolutely not work by doing ```addr » PAGE_TABLE_BITS - 1MB```.
Instead ```((free_page_addr & PE_BASE_ADDR_MASK) - MEM_START) / PAGE_SIZE```is used now.

## Syncronization of paging structures
List of free pages and page status table are shared resources and therefore need to be accessed carefully to avoid race conditions. 
They will be protected by a simple lock. 

In addition to that pages will need protection while being modified or setup (for example during swaps). This happens through the usage of the pinning functionaity. Every page returned by the helper function get_free_page_addr will be marked as pinned by default. This means it can be used without trouble before being deployed and (usually) unpinned. 

Locking will not be used in memory_init as during startup there is nothing to interrupt this function. 

## Changes physical page status table
In our design document the only members of the ``page_status_t`` struct
was ``bool_t pinned``, ``uint32_t swap_loc``, ``uint32_t *pte``. In the implementation
we found that we needed additional data, and ended up with:
```
typedef struct page_status {
    bool_t pinned;
    pcb_t *owner;
    uint32_t *pte;
    uint32_t vaddr;
} page_status_t;
```

This was changed because we found that we needed ``swap_size``, ``swap_loc`` and ``start_pc`` from ``pcb_t`` 
in order to calculate the correct swap area for a process. The virtual address which this
page represents was needed to index correctly into the given process' swap space.

## Changes in init_memory()
The display frame buffer area listed in our design document is wrong.
The correct address is 0xB8000 - 0xB8FFF, with the starting address
being represented by the SCREEN_ADDR constant.

We do not have to set swap_loc for the pages created in init_memory()
as said in the design document. 
All these pages will be pinned, and therefore will never be swapped out.

## Changes in setup_page_table()
The description of how we should set up the pages for the user stack is
slightly wrong. The stack takes up two physical pages, not two page tables.
For each process we therefore allocate three physical pages, one for the page
directory, one for the page table which will map the stack and then two pages
to store the actual stack data on.
