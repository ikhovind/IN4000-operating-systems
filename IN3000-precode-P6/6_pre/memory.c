/*
 * memory.c
 *
 * Note:
 * There is no separate swap area. When a data page is swapped out, it is
 * stored in the location it was loaded from in the process' image. This means
 * it's impossible to start two processes from the same image without messing
 * up the already executing process. It also means that we cannot use the
 * program disk anymore.
 *
 * Best viewed with tabs set to 4 spaces.
 */

#include "common.h"
#include "kernel.h"
#include "scheduler.h"
#include "memory.h"
#include "thread.h"
#include "util.h"
#include "interrupt.h"
#include "tlb.h"
#include "usb/scsi.h"
#include "usb/error.h"
#include "usb/debug.h"


page_status_t page_status_table[PAGEABLE_PAGES];
lock_t page_status_lock;

free_page_t free_page_table[PAGEABLE_PAGES];
lock_t free_page_lock;

uint32_t page_choice_table[PAGEABLE_PAGES];

free_page_t *free_page_head;

uint32_t *kernel_page_dir;

/* Use virtual address to get index in page directory.  */
static inline uint32_t get_directory_index(uint32_t vaddr)
{
    return (vaddr & PAGE_DIRECTORY_MASK) >> PAGE_DIRECTORY_BITS;
}

/*
 * Use virtual address to get index in a page table.  The bits are
 * masked, so we essentially get a modulo 1024 index.  The selection
 * of which page table to index into is done with
 * get_directory_index().
 */
static inline uint32_t get_table_index(uint32_t vaddr)
{
    return (vaddr & PAGE_TABLE_MASK) >> PAGE_TABLE_BITS;
}

// see memory.h
void initialize_free_page_table(void) {
    for (uint32_t i = 0; i < PAGEABLE_PAGES; i++) {
        free_page_table[i] = (free_page_t) {
            .base_address = (MEM_START + i * PAGE_SIZE),
            .next = NULL, 
        };
        if (i < PAGEABLE_PAGES - 1) {
            free_page_table[i].next = &free_page_table[i + 1];
        }
    }
    free_page_head = &free_page_table[0];
}

// see memory.h
void initialize_page_status_table(void) {
    for (uint32_t i = 0; i < PAGEABLE_PAGES; i++) {
        page_status_table[i] = (page_status_t) {
            .pinned = FALSE,
            .owner = NULL,
            .pte = NULL,
            .vaddr = 0,
        };
    }
}

// see memory.h
uint32_t get_kernel_memory_page_table() {
    uint32_t page_table_addr = fetch_empty_page_addr();

    uint32_t* page_table_ptr = (uint32_t*) page_table_addr;


    for (int i = 0; i < PAGE_N_ENTRIES; i++) {
        uint32_t virtual_address = i * PAGE_SIZE;

        // If we are within display frame buffer range, we set the u/s bit
        // in order to allow user processes to access the framebuffer.
        // 0xb8000 - 0xb8fff is the range for the framebuffer
        if (virtual_address == SCREEN_ADDR) {
            page_table_ptr[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, virtual_address);
        }
        else {
            page_table_ptr[i] = get_page_table_entry(PRESENT, WRITEABLE, PROTECTED, virtual_address);
        }
    }
    page_status_table[STATUS_TABLE_INDEX(page_table_addr)] = (page_status_t){
        .pinned = TRUE,
        .owner = NULL, // pinned pages don't need an owner
        .pte = 0, // not used for pinned pages
        .vaddr = 0,
    };
    
    return page_table_addr;
}

/*
 * init_memory()
 *
 * called once by _start() in kernel.c
 * You need to set up the virtual memory map for the kernel here.
 */
void init_memory(void)
{
    // initialize the free page list
    lock_init(&free_page_lock);
    // initialize physical page status table
    lock_init(&page_status_lock);

    initialize_free_page_table();

    initialize_page_status_table();

    // set up the page dir and first page table for the kernel threads
    uint32_t page_dir_addr = fetch_empty_page_addr();

    uint32_t* page_dir_ptr = (uint32_t*) page_dir_addr;

    page_dir_ptr[0] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, get_kernel_memory_page_table());

    for (int i = 1; i < PAGE_N_ENTRIES; i++) {
        page_dir_ptr[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
    }

    page_status_table[STATUS_TABLE_INDEX(page_dir_addr)] = (page_status_t){
        .pinned = TRUE,
        .owner = NULL, // pinned pages don't need an owner
        .pte = 0,
        .vaddr = 0,
    };

    // save the page dir address, as it will be used later when setting up threads
    kernel_page_dir = page_dir_ptr;

}

/*
 * This function identity maps memory ranges. It is used by
 * the USB subsystem to map device registers in high memory.
 *
 * It is only the EHCI (USB 2.0) host controller driver that
 * needs this function. The UHCI (USB 1.1) host controller
 * driver registers are in low memory, and should be mapped
 * in automatically with the first 4 MB of memory. Since it
 * is only on hardware that the EHCI driver is necessary,
 * this function is NOT required to make the project work in
 * bochs. It must, however, be implemented for the project
 * to run on hardware.
 *
  *
 * @address:  A physical location for device registers. This
 *            address must be mapped one-to-one to virtual
 *            memory.
 * @size:     Size of the physical memory that it is required
 *            to map.
 */
int identity_map(uint32_t address, uint32_t size)
{
    for (int curr_addr = address; curr_addr < address + size; curr_addr += PAGE_SIZE) {
        // check if page table is already present in page dir
        uint32_t page_dir_entry = kernel_page_dir[get_directory_index(curr_addr)];
        uint32_t page_table_addr;
        if (page_dir_entry & PE_P) {
            // If already present then just use existing page table
            page_table_addr = page_dir_entry & PE_BASE_ADDR_MASK;
        }
        else {
            // If not present then create a new page table
            page_table_addr = fetch_empty_page_addr();

            page_status_table[STATUS_TABLE_INDEX(page_table_addr)] = (page_status_t){
                .pinned = TRUE,
                .owner = NULL, // pinned pages don't need an owner
                .pte = &kernel_page_dir[get_directory_index(curr_addr)],
                .vaddr = 0,
            };
        }
        uint32_t* page_table_ptr = (uint32_t*) page_table_addr;

        uint32_t page_table_idx = get_table_index(curr_addr);

        // if the page table entry is already present, we need to
        // return an error
        if (page_table_ptr[page_table_idx] & PE_P) {
            ASSERT2(0, "Cannot identity map page table entry that is already present");
            return ERR_DEV_MAP;
        }

        page_table_ptr[page_table_idx] =  get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, curr_addr & PE_BASE_ADDR_MASK);
        kernel_page_dir[get_directory_index(curr_addr)] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, page_table_addr);
    }

    return 0;
}

void setup_page_table(pcb_t *p)
{
    if (p->is_thread) {
        p->page_directory = kernel_page_dir;
    }
    else {
        rsprintf("Setting up page table for process %d\n", p->pid);
        uint32_t page_dir_addr = fetch_empty_page_addr();
        uint32_t *page_dir_ptr = (uint32_t*) page_dir_addr;

        page_status_table[STATUS_TABLE_INDEX(page_dir_addr)] = (page_status_t){
            .pinned = TRUE,
            .owner = p,
            .pte = 0,
            .vaddr = 0,
        };

        for (int i = 0; i < PAGE_N_ENTRIES; i++) {
            // copy over the memory mapped parts of the kernel page directory
            // Protections for kernel memory are in place in the kernel page table
            page_dir_ptr[i] = kernel_page_dir[i] | PE_US;
        }

        uint32_t dist_to_prev_page = (PROCESS_STACK % PAGE_SIZE);

        if (dist_to_prev_page == 0) {
            dist_to_prev_page = PAGE_SIZE;
        }

        // The stack is over multiple pages. We want to find the
        // starting address of the page which includes PROCESS_STACK
        uint32_t addr_of_top_stack_page = PROCESS_STACK - dist_to_prev_page;

        for (uint32_t i = addr_of_top_stack_page; i >= PROCESS_STACK - STACK_SIZE; i -= PAGE_SIZE) {
            uint32_t page_dir_idx = get_directory_index(i);
            // If page dir entry is not present, create one
            if (!(page_dir_ptr[page_dir_idx] & PE_P)) {
                uint32_t page_table_addr = fetch_empty_page_addr();

                page_status_table[STATUS_TABLE_INDEX(page_table_addr)] = (page_status_t){
                    .pinned = TRUE,
                    .owner = p,
                    .pte = 0, // not used for pinned pages
                    .vaddr = 0,
                };

                page_dir_ptr[page_dir_idx] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, page_table_addr);
            }

            uint32_t* page_table_ptr = (uint32_t*) (page_dir_ptr[page_dir_idx] & PE_BASE_ADDR_MASK);
            uint32_t page_table_entry = page_table_ptr[get_table_index(i)];

            // if page table entry is not present, create one
            if (!(page_table_entry & PE_P)) {
                uint32_t stack_content_page_addr = fetch_empty_page_addr();
                
                // Pin content of the stack content
                page_status_table[STATUS_TABLE_INDEX(stack_content_page_addr)] = (page_status_t){
                    .pinned = TRUE,
                    .owner = p,
                    .pte = 0,
                    .vaddr = 0,
                };


                page_table_ptr[get_table_index(i)] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, stack_content_page_addr);
            }
        }


        p->page_directory = page_dir_ptr;
    }
}
/*
 * called by exception_14 in interrupt.c (the faulting address is in
 * current_running->fault_addr)
 *
 * Interrupts are on when calling this function.
 */
void page_fault_handler(void)
{
    // debug print statement to see number of pinned pages
    long eflags = CLI_FL();
    int count_pinned = 0;
    for (int i = 0; i < PAGEABLE_PAGES; i++) {
        if (page_status_table[i].pinned) count_pinned++; 
    }
    rsprintf("Amount of pinned pages: %d \n", count_pinned);
    STI_FL(eflags);

    current_running->page_fault_count++;
    rsprintf("Faulting address: %x\n", current_running->fault_addr);
    if (current_running->error_code & PE_P) { // P=1, other error

        rsprintf("Page fault: P=1, W/R=%d, U/S=%d. Exiting %s %d.\n", 
                 (current_running->error_code & PE_RW) ? 1 : 0,
                 (current_running->error_code & PE_US) ? 1 : 0,
                 (current_running->is_thread) ? "thread" : "process",
                 current_running->pid);
        exit();
    }

    uint32_t vaddr = current_running->fault_addr;
    uint32_t page_dir_entry = current_running->page_directory[get_directory_index(vaddr)];
    // fetch_empty_page_addr calls swap_out which flushes the TLB
    uint32_t free_page_addr = fetch_empty_page_addr();
    uint32_t* free_page_addr_ptr = (uint32_t*) free_page_addr;

    // If we have hit an address that is marked as not present in the page directory
    if (!(PE_P & page_dir_entry))
    {
        // set up fresh, writable, unprotected page table
        for (int i  = 0; i < PAGE_N_ENTRIES; i++) {
            free_page_addr_ptr[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
        }

        int idx = STATUS_TABLE_INDEX(free_page_addr);
        page_status_table[idx].pinned = TRUE; // page tables need to be pinned
        page_status_table[idx].owner = NULL; // pinned pages are not swapped out
        page_status_table[idx].pte = &current_running->page_directory[get_directory_index(vaddr)];
        page_status_table[idx].vaddr = 0;

        // set present bit and address to page table in page directory
        page_dir_entry |= PE_P;
        page_dir_entry &= ~PE_BASE_ADDR_MASK; //clear the address bits
        page_dir_entry |= (free_page_addr & PE_BASE_ADDR_MASK);
        current_running->page_directory[get_directory_index(vaddr)] = page_dir_entry;


        return;
    }
    else // page dir entry is present
    {
        uint32_t* page_table_ptr = (uint32_t*) (page_dir_entry & PE_BASE_ADDR_MASK);
        uint32_t page_table_entry = page_table_ptr[get_table_index(vaddr)];
        if(!(PE_P & page_table_entry)) 
        {
            swap_in(current_running, vaddr, free_page_addr_ptr);

            int idx = STATUS_TABLE_INDEX(free_page_addr);
            //page_status_table[idx].pinned = FALSE; 
            page_status_table[idx].owner = current_running;
            page_status_table[idx].pte = &page_table_ptr[get_table_index(vaddr)];
            page_status_table[idx].vaddr = vaddr;

            // set present bit and address to page in page table   
            page_table_entry |= PE_P;
            page_table_entry &= ~PE_BASE_ADDR_MASK; //clear the address bits
            page_table_entry |= (free_page_addr & PE_BASE_ADDR_MASK);
            page_table_ptr[get_table_index(vaddr)] = page_table_entry;

            // page may now be subject to race conditions 
            page_status_table[idx].pinned = FALSE; 
            return;   
        }
        else // page should be missing but is marked as valid
        {
            // should never be reached
            ASSERT2(0, "P=0 but PTE is marked as valid");
        }
    }
}

/*
 * This function is called by the kernel to fetch a free page.
 * Returned pages will be marked as pinned to avoid race conditions.
 * Pages need to be unpinned before being deployed.
 */
uint32_t fetch_empty_page_addr(void)
{
    uint32_t page_status_idx;
    lock_acquire(&free_page_lock);
    lock_acquire(&page_status_lock);

    if (free_page_head != 0) {
        rsprintf("There was a free page when fetching\n");
        uint32_t base_address = free_page_head->base_address;
        page_status_idx = STATUS_TABLE_INDEX(base_address);
        free_page_head = free_page_head->next;
    }

    else { // must swap out a random page
        rsprintf("No free page when fetching\n");

        // count number of pinned pages
        uint32_t free_pages = 0;
        for (int i = 0; i < PAGEABLE_PAGES; i++) {
            if (!page_status_table[i].pinned) {
                // store all free pages in page_choice_table
                page_choice_table[free_pages] = i;
                free_pages++;
            }
        }
        ASSERT2(free_pages > 0, "All pages are pinned");

        // Randomly select one of the free pages
        page_status_idx = page_choice_table[rand() % free_pages];

        *page_status_table[page_status_idx].pte &= ~PE_P; 
        swap_out(page_status_table[page_status_idx].owner, 
                (uint32_t) page_status_table[page_status_idx].vaddr, 
                (uint32_t*) (MEM_START + page_status_idx * PAGE_SIZE));
    }
    page_status_table[page_status_idx].pinned = TRUE;
    lock_release(&page_status_lock);
    lock_release(&free_page_lock);

    return MEM_START + page_status_idx * PAGE_SIZE;
}

uint32_t get_page_table_entry(present_bit_t present, writeable_bit_t writeable, user_super_bit_t u_s, uint32_t page_base_addr) {
    uint32_t entry = 0;
    if (present == PRESENT) {
        entry |= PE_P;
    }
    if (writeable == WRITEABLE) {
        entry |= PE_RW;
    }
    if (u_s == NOT_PROTECTED) {
        entry |= PE_US;
    }
    entry |= (page_base_addr & PE_BASE_ADDR_MASK);

    return entry;
}

void swap_out(pcb_t* owner, uint32_t vaddr, uint32_t *page) {
    // aligned to 4KB page relative to proc_base_sector
    uint32_t aligned_swap_loc = get_aligned_swap_loc(vaddr, owner);

    int rc = scsi_write(aligned_swap_loc, get_remaining_sectors(aligned_swap_loc, owner), (char*)page);

    flush_tlb_entry(vaddr);

    if (rc != 0) {
        rsprintf("Error writing to disk: %d\n", rc);
        return;
    }
}

void swap_in(pcb_t *owner, uint32_t vaddr, uint32_t *page) {
    // aligned to 4KB page relative to proc_base_sector
    uint32_t aligned_starting_loc = get_aligned_swap_loc(vaddr, owner);

    int rc = scsi_read(aligned_starting_loc, get_remaining_sectors(aligned_starting_loc, owner), (char*)page);

    if (rc != 0) {
        rsprintf("Error reading from disk: %d\n", rc);
        return;
    }
}

// see memory.h
uint32_t get_aligned_swap_loc(uint32_t vaddr, pcb_t *owner) {
    // Find out what block "offset" from process start the virtual address is
    uint32_t vaddr_block = (vaddr - owner->start_pc) / SECTOR_SIZE;
    // This offset has to be on a 4KB boundary, so align by 8 blocks
    uint32_t aligned_vaddr_block = vaddr_block - (vaddr_block % SECTORS_PER_PAGE);

    // Then we load 4KB page, starting from process start
    return owner->swap_loc + aligned_vaddr_block;
}

/* This helper function returns the remaining sectors on USB that belong
 * to the given process. 
 * Result must be lower than maximum number of sectors per page. */
int get_remaining_sectors(int start_sector, pcb_t* p) {
    int end_of_proc = p->swap_size + p->swap_loc;
    int remaining_sectors = end_of_proc - start_sector > 0 ? end_of_proc - start_sector : 0;
    return remaining_sectors > SECTORS_PER_PAGE ? SECTORS_PER_PAGE : remaining_sectors;
}

