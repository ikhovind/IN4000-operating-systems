#ifndef MEMORY_H
#define MEMORY_H

#include "kernel.h"

enum {
    /* physical page facts */
    PAGE_SIZE = 4096,
    PAGE_N_ENTRIES = (PAGE_SIZE / sizeof(uint32_t)),
    SECTORS_PER_PAGE = (PAGE_SIZE / SECTOR_SIZE),

    PTABLE_SPAN = (PAGE_SIZE * PAGE_N_ENTRIES),

    /* page directory/table entry bits (PMSA p.235 and p.240) */
    PE_P = 1 << 0,                  /* present */
    PE_RW = 1 << 1,                 /* read/write */
    PE_US = 1 << 2,                 /* user/supervisor */
    PE_PWT = 1 << 3,                /* page write-through */
    PE_PCD = 1 << 4,                /* page cache disable */
    PE_A = 1 << 5,                  /* accessed */
    PE_D = 1 << 6,                  /* dirty */
    PE_BASE_ADDR_BITS = 12,         /* position of base address */
    PE_BASE_ADDR_MASK = 0xfffff000, /* extracts the base address */

    /* Constants to simulate a very small physical memory. */
    MEM_START = 0x100000, /* 1MB */
    PAGEABLE_PAGES = 38,
    MAX_PHYSICAL_MEMORY = (MEM_START + PAGEABLE_PAGES * PAGE_SIZE),

    /* number of kernel page tables */
    N_KERNEL_PTS = 1,

    PAGE_DIRECTORY_BITS = 22,           /* position of page dir index */
    PAGE_TABLE_BITS = 12,               /* position of page table index */
    PAGE_DIRECTORY_MASK = 0xffc00000,   /* page directory mask */
    PAGE_TABLE_MASK = 0x003ff000,       /* page table mask */
    PAGE_MASK = 0x00000fff,             /* page offset mask */
    /* used to extract the 10 lsb of a page directory entry */
    MODE_MASK = 0x000003ff,

    PAGE_TABLE_SIZE = (1024 * 4096 - 1) /* size of a page table in bytes */
};


#define STATUS_TABLE_INDEX(page_addr) \
    ((((uint32_t) page_addr & PE_BASE_ADDR_MASK) - MEM_START) / PAGE_SIZE)

typedef enum {
    NOT_PRESENT = 0,
    PRESENT = 1
} present_bit_t;

typedef enum {
    NOT_WRITEABLE = 0,
    WRITEABLE = 1
} writeable_bit_t;

typedef enum {
    PROTECTED = 0,
    NOT_PROTECTED = 1
} user_super_bit_t;

typedef struct free_page {
    uint32_t base_address; // baseaddress of 4kB page
    struct free_page *next; // next free page ;
} free_page_t ;

typedef struct page_status {
    bool_t pinned;
    pcb_t *owner;
    uint32_t *pte;
    uint32_t vaddr;
} page_status_t;

extern page_status_t page_status_table[PAGEABLE_PAGES];

extern free_page_t free_page_table[PAGEABLE_PAGES];

extern free_page_t *free_page_head;

extern uint32_t* kernel_page_dir;

/* Prototypes */
/* Initialize the memory system, called from kernel.c: _start() */
void init_memory(void);

/**
 * Initialize the linked list and array of free pages.
 *
 * Sets up the base address as well as the next pointer for each page.
 */
void initialize_free_page_table(void);

/**
 * Initialize the page status table.
 *
 * Mark all pages as not pinned
 */
void initialize_page_status_table(void);

/**
 * Initialize and return a page table to be used for the first
 * element in the kernel page directory.
 *
 * Sets up the necessary protection bits for the frame buffer and the rest
 * of kernel memory. Pins the page table before returning
 *
 * Returns: The address of a pinned page table, containing the page table entries.
 */
uint32_t get_kernel_memory_page_table();

/**
 * Calculate the sector to swap to, for the given pcb and the given virtual address.
 */
uint32_t get_aligned_swap_loc(uint32_t vaddr, pcb_t *owner);

int get_remaining_sectors(int start_setor, pcb_t* proc);

/* Identity map memory ranges (used by USB subsystem) */
int identity_map(uint32_t address, uint32_t size);

/*
 * Set up a page directory and page table for the process. Fill in
 * any necessary information in the pcb.
 */
void setup_page_table(pcb_t * p);

/*
 * Page fault handler, called from interrupt.c: exception_14().
 * Should handle demand paging
 */
void page_fault_handler(void);

uint32_t fetch_empty_page_addr(void);

uint32_t get_page_table_entry(present_bit_t present, writeable_bit_t writeable, user_super_bit_t u_s, uint32_t page_base_addr);

void swap_out(pcb_t* owner, uint32_t vaddr, uint32_t *page);

void swap_in(pcb_t *owner, uint32_t vaddr, uint32_t *page);

#endif /* !MEMORY_H */
