# Changes from the design document
## Index in physical_page_status
Calculating the index of a physical page in the status table does absolutely not work by doing ```addr » PAGE_TABLE_BITS - 1MB```.
Instead ```((free_page_addr & PE_BASE_ADDR_MASK) - MEM_START) / PAGE_SIZE```is used now.