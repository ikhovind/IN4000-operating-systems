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


page_status_t physical_page_status[PAGEABLE_PAGES];

free_page_t free_page_table[PAGEABLE_PAGES];

free_page_t *free_page_head;

uint32_t *kernel_page_dir;

uint32_t index_buf[100];
uint32_t index_counter = 0;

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

/*
 * init_memory()
 *
 * called once by _start() in kernel.c
 * You need to set up the virtual memory map for the kernel here.
 */
void init_memory(void)
{
    // first initialize the free page list
    for (uint32_t i = 0; i < PAGEABLE_PAGES; i++) {
        free_page_table[i] = (free_page_t) {
            .base_address = (uint32_t *) (MEM_START + i * PAGE_SIZE),
            .next = NULL, 
        };
        if (i < PAGEABLE_PAGES - 1) {
            free_page_table[i].next = &free_page_table[i + 1];
        }
    }

    free_page_head = &free_page_table[0];

    // then set up the page dir and first page table for the kernel threads
    uint32_t* page_dir_addr = (uint32_t*) fetch_empty_page_addr();
    uint32_t* page_table_base = (uint32_t*) fetch_empty_page_addr();

    for (int i = 0; i < PAGE_N_ENTRIES; i++) {
        uint32_t virtual_address = i * PAGE_SIZE;

        // If we are within display frame buffer range, we set the u/s bit
        // in order to allow user processes to access the framebuffer.
        // 0xb8000 - 0xb8fff is the range for the framebuffer
        if (virtual_address == SCREEN_ADDR) {
            rsprintf("Setting up framebuffer mapping\n");
            page_table_base[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, virtual_address);
        }
        else {
            page_table_base[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, virtual_address);
        }
    }

    // need to set as not protected, because some parts of the page directory must be reachable
    // by user processes
    page_dir_addr[0] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, (uint32_t) page_table_base);
    rsprintf("page_dir_addr[0] is %x\n", page_dir_addr[0]);

    for (int i = 1; i < PAGE_N_ENTRIES; i++) {
        page_dir_addr[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
    }

    physical_page_status[STATUS_TABLE_INDEX(page_dir_addr)] = (page_status_t){
        .pinned = TRUE,
        .owner = NULL, // pinned pages don't need an owner
        .pte = page_dir_addr,
        .vaddr = (uint32_t*) 0,
    };

    physical_page_status[STATUS_TABLE_INDEX(page_table_base)] = (page_status_t){
        .pinned = TRUE,
        .owner = NULL, // pinned pages don't need an owner
        .pte = page_table_base, // TODO is this correct
        .vaddr = (uint32_t*) 0,
    };

    // save the page dir address, as it will be used later when setting up threads
    kernel_page_dir = page_dir_addr;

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

    enter_critical();
    // check if page table is already present in page dir
    uint32_t page_dir_entry = kernel_page_dir[get_directory_index(address)];
    uint32_t page_table_addr;
    if (!(page_dir_entry & PE_P)) {
        page_table_addr = fetch_empty_page_addr();

        physical_page_status[STATUS_TABLE_INDEX(page_table_addr)] = (page_status_t){
            .pinned = TRUE,
            .owner = NULL, // pinned pages don't need an owner
            .pte = &kernel_page_dir[get_directory_index(address)],
            .vaddr = (uint32_t*) 0,
        };
    }
    else {
        page_table_addr = page_dir_entry & PE_BASE_ADDR_MASK;
    }

    

    for (int i = address; i < address + size; i += PAGE_SIZE) {
        uint32_t page_table_idx = get_table_index(i);
        ((uint32_t*) page_table_addr)[page_table_idx] = (i & PE_BASE_ADDR_MASK) | PRESENT | PE_RW | PE_US | PE_PWT | PE_PCD;
    }

    kernel_page_dir[get_directory_index(address)] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, page_table_addr);
    kernel_page_dir[get_directory_index(address)] |= PE_PWT;
    kernel_page_dir[get_directory_index(address)] |= PE_PCD;

    index_buf[index_counter] = get_directory_index(address);
    index_counter++;
    //
    leave_critical();

    return 0;
}

void setup_page_table(pcb_t *p)
{
    if (p->is_thread) {
        p->page_directory = kernel_page_dir;
    }
    else {
        rsprintf("Setting up page table for process %d\n", p->pid);
        uint32_t *page_dir_base = (uint32_t*) fetch_empty_page_addr();

        physical_page_status[STATUS_TABLE_INDEX(page_dir_base)] = (page_status_t){
            .pinned = TRUE,
            .owner = p,
            .pte = 0,
            .vaddr = (uint32_t*) 0,
        };

        rsprintf("Fetched empty page addr: %x\n", page_dir_base);
        for (int i = 0; i < PAGE_N_ENTRIES; i++) {
            // copy over the kernel page directory
            page_dir_base[i] = kernel_page_dir[i];
        }

        // TODO change this when implementing kernel identity map
        for (int i = 1; i < PAGE_N_ENTRIES; i++) {
            page_dir_base[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
        }

        for (int i = 0; i < index_counter; i++) {
            rsprintf("Index buf %d: %x\n", i, index_buf[i]);
            page_dir_base[index_buf[i]] = kernel_page_dir[index_buf[i]];
        }

        rsprintf("Done copying over\n");

        uint32_t* stack_table = (uint32_t*) fetch_empty_page_addr();
        uint32_t upper_stack_content = fetch_empty_page_addr();
        uint32_t lower_stack_content = fetch_empty_page_addr();

        uint32_t stack_dir_entry = get_directory_index(PROCESS_STACK);
        uint32_t stack_table_entry_high = get_table_index(PROCESS_STACK);
        uint32_t stack_table_entry_low = stack_table_entry_high -1;

        page_dir_base[stack_dir_entry] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, (uint32_t) stack_table); 

        for (int i = 0; i < PAGE_N_ENTRIES; i++) {
            if (i == stack_table_entry_low) {
                stack_table[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, lower_stack_content);
            }
            else if (i == stack_table_entry_high) {
                stack_table[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, upper_stack_content);
            }
            else {
                stack_table[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
            }
        }

        physical_page_status[STATUS_TABLE_INDEX(stack_table)] = (page_status_t){
            .pinned = TRUE,
            .owner = p,
            .pte = &page_dir_base[stack_dir_entry],
            .vaddr = (uint32_t*) 0,
        };
        physical_page_status[STATUS_TABLE_INDEX(upper_stack_content)] = (page_status_t){
            .pinned = TRUE,
            .owner = p,
            .pte = &stack_table[stack_table_entry_high],
            .vaddr = (uint32_t*) 0,
        };
        physical_page_status[STATUS_TABLE_INDEX(lower_stack_content)] = (page_status_t){
            .pinned = TRUE,
            .owner = p,
            .pte = &page_dir_base[stack_table_entry_low],
            .vaddr = (uint32_t*) 0,
        };

        p->page_directory = page_dir_base;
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
    current_running->page_fault_count++;
    if (current_running->error_code & PE_P) { // P=1, other error

        rsprintf("Page fault: P=1, W/R=%d, U/S=%d. Exiting %s %d.\n", 
                 (current_running->error_code & PE_RW) ? 1 : 0,
                 (current_running->error_code & PE_US) ? 1 : 0,
                 (current_running->is_thread) ? "thread" : "process",
                 current_running->pid);
        rsprintf("Faulting address: %x\n", current_running->fault_addr);
        uint32_t cr0_wp = 0;

        __asm__ volatile ("movl %%cr0, %0" : "=r" (cr0_wp));
        rsprintf("CR0 WP: %x\n", cr0_wp);
        exit();
    }

    uint32_t vaddr = current_running->fault_addr;
    uint32_t page_dir_entry = current_running->page_directory[get_directory_index(vaddr)];
    // fetch_empty_page_addr calls swap_out which flushes the TLB
    uint32_t free_page_addr = fetch_empty_page_addr();

    if (!(PE_P & page_dir_entry))
    {
        /* !! cannot simply use swap in when loading a new page table!! 
         * This is not part of any program on USB, therfore a new table
         * needs to be created and properly loaded at the empty spot
         * */
        // set up fresh, writable, unprotected page table
        uint32_t* free_page_addr_ptr = (uint32_t*) free_page_addr;
        for (int i  = 0; i < PAGE_N_ENTRIES; i++) {
            free_page_addr_ptr[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, 0);
        }

        int idx = STATUS_TABLE_INDEX(free_page_addr);
        physical_page_status[idx].pinned = TRUE; // page tables need to be pinned
        physical_page_status[idx].owner = NULL; // pinned pages are not swapped out
        physical_page_status[idx].pte = &current_running->page_directory[get_directory_index(vaddr)];
        physical_page_status[idx].vaddr = 0;

        // set present bit and address to page table in page directory
        page_dir_entry |= PE_P;
        page_dir_entry &= ~PE_BASE_ADDR_MASK; //clear the address bits
        page_dir_entry |= (free_page_addr & PE_BASE_ADDR_MASK);
        current_running->page_directory[get_directory_index(vaddr)] = page_dir_entry;

        return;
    }
    else // page dir entry is present
    {
        uint32_t* page_table_base = page_dir_entry & PE_BASE_ADDR_MASK;
        uint32_t page_table_entry = page_table_base[get_table_index(vaddr)];
        if(!(PE_P & page_table_entry)) 
        {
            swap_in(current_running->swap_loc, vaddr, free_page_addr);

            int idx = STATUS_TABLE_INDEX(free_page_addr);
            physical_page_status[idx].pinned = FALSE; 
            physical_page_status[idx].owner = current_running;
            physical_page_status[idx].pte = &page_table_base[get_table_index(vaddr)];
            physical_page_status[idx].vaddr = (uint32_t*) vaddr;

            // set present bit and address to page in page table   
            page_table_entry |= PE_P;
            page_table_entry &= ~PE_BASE_ADDR_MASK; //clear the address bits
            page_table_entry |= (free_page_addr & PE_BASE_ADDR_MASK);
            page_table_base[get_table_index(vaddr)] = page_table_entry;

            return;   
        }
        else // page should be missing but is marked as valid
        {
            // should never be reached
            ASSERT2(0, "P=0 but PTE is marked as valid");
        }
    }
}

uint32_t fetch_empty_page_addr(void)
{
    if (free_page_head != 0) {
        rsprintf("There was a free page when fetching\n");
        uint32_t* base_addr = free_page_head->base_address;
        free_page_head = free_page_head->next;
        return (uint32_t) base_addr;
    }
    rsprintf("No free page when fetching\n");

    uint32_t random_num = rand() % PAGEABLE_PAGES;

    while (physical_page_status[random_num].pinned) {
        random_num = rand() % PAGEABLE_PAGES;
    }

    swap_out(physical_page_status[random_num].owner, (uint32_t) physical_page_status[random_num].vaddr, (uint32_t*) (MEM_START + random_num * PAGE_SIZE));

    *physical_page_status[random_num].pte &= ~PE_P; 

    return MEM_START + random_num * PAGE_SIZE;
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
    uint32_t aligned_swap_loc = get_aligned_swap_loc(owner->swap_loc, vaddr);

    int rc = scsi_write(aligned_swap_loc, get_remaining_sectors(aligned_swap_loc, owner), (char*)page);

    flush_tlb_entry(vaddr);

    if (rc != 0) {
        rsprintf("Error writing to disk: %d\n", rc);
        return;
    }
}

void swap_in(int proc_base_sector, uint32_t vaddr, uint32_t *page) {
    // aligned to 4KB page relative to proc_base_sector
    uint32_t aligned_starting_loc = get_aligned_swap_loc(proc_base_sector, vaddr);

    int rc = scsi_read(aligned_starting_loc, get_remaining_sectors(aligned_starting_loc, current_running), (char*)page);

    if (rc != 0) {
        rsprintf("Error reading from disk: %d\n", rc);
        return;
    }
}

uint32_t get_aligned_swap_loc(int proc_base_sector, uint32_t vaddr) {
    // Find out what block "offset" from process start the virtual address is
    uint32_t vaddr_block = (vaddr - 0x1000000) / SECTOR_SIZE;
    // This offset has to be on a 4KB boundary, so align by 8 blocks
    uint32_t aligned_vaddr_block = vaddr_block - (vaddr_block % SECTORS_PER_PAGE);

    // Then we load 4KB page, starting from process start
    return proc_base_sector + aligned_vaddr_block;
}

/* This helper function returns the remaining sectors on USB that belong
 * to the given process. 
 * Result must be lower than maximum number of sectors per page. */
int get_remaining_sectors(int start_sector, pcb_t* p) {
    int end_of_proc = p->swap_size + p->swap_loc;
    int remaining_sectors = end_of_proc - start_sector > 0 ? end_of_proc - start_sector : 0;
    return remaining_sectors > SECTORS_PER_PAGE ? SECTORS_PER_PAGE : remaining_sectors;
}

