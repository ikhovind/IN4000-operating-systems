# Changes from the design document
## Index in physical_page_status
Calculating the index of a physical page in the status table does absolutely not work by doing ```addr » PAGE_TABLE_BITS - 1MB```.
Instead ```((free_page_addr & PE_BASE_ADDR_MASK) - MEM_START) / PAGE_SIZE```is used now.

## Changes physical page status table
In our design document the only members of the ``page_status_t`` struct
was ``bool_t pinned``, ``uint32_t swap_loc``, ``uint32_t *pte``. In the implementation
we found that we needed additional data, and added ``bool_t pinned``, ``uint32_t swap_loc``,
``pcb_t *owner`` and ``uint32_t *vaddr``.

This was changed because we found that we needed the swap_size in orde rto ensure that
we do not write past the valid swap area of the given proecss. We needed the virtual address
which points to this physical page in order to swap to the correct location.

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
