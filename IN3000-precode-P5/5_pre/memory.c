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

/*
 * init_memory()
 *
 * called once by _start() in kernel.c
 * You need to set up the virtual memory map for the kernel here.
 */
void init_memory(void)
{
    // first initialize the free page list
    free_page_t *curr = free_page_head;

    for (uint32_t i = 0; i < PAGEABLE_PAGES; i++) {
        free_page_t *prev = curr;
        *curr = (free_page_t) {
            .base_address = (uint32_t *) (MEM_START + i * PAGE_SIZE),
            .next = NULL, 
        };
        curr = curr->next;
        prev->next = curr;
    }

    // then set up the page dir and first page table for the kernel threads
    uint32_t* page_dir_addr = fetch_empty_page_addr();
    uint32_t* page_table_addr = fetch_empty_page_addr();

    for (int i = 0; i < 1024; i++) {
        uint32_t page_base_addr = (uint32_t) 0 + i * PAGE_SIZE;

        // If we are within display frame buffer range, we set the u/s bit
        // in order to allow user processes to access the framebuffer.
        if (page_base_addr >= 0x000A0000 && page_base_addr <= 0x000BFFFF) {
            page_table_addr[i] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, page_base_addr);
        }
        else {
            page_table_addr[i] = get_page_table_entry(PRESENT, WRITEABLE, PROTECTED, page_base_addr);
        }
    }

    // need to set as not protected, because some parts of the page directory must be reachable
    // by user processes
    page_dir_addr[0] = get_page_table_entry(PRESENT, WRITEABLE, NOT_PROTECTED, *page_table_addr);

    for (int i = 1; i < 1024; i++) {
        page_dir_addr[i] = get_page_table_entry(NOT_PRESENT, WRITEABLE, NOT_PROTECTED, *page_table_addr);
    }

    // TODO - is it correct to use directory index here?
    uint32_t page_dir_phys_addr = get_directory_index(*page_dir_addr);
    uint32_t page_table_phys_addr = get_directory_index(*page_table_addr);

    physical_page_status[page_dir_phys_addr] = (page_status_t){
        .pinned = TRUE,
        .swap_loc = 0x8000, // TODO - is this correct, we can't access KERNEL_LOCATION, so maybe we are supposed to use
        // some other constant?
        .pte = 0// TODO what to set here?,
    };

    physical_page_status[page_table_phys_addr] = (page_status_t){
        .pinned = TRUE,
        .swap_loc = 0x8000,
        .pte = 0// TODO what to set here?,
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
    return ERR_DEV_MAP;
}

void setup_page_table(pcb_t *p)
{
    if (p->is_thread) {
        p->page_directory = kernel_page_dir;
    }
    else {
        uint32_t *page_dir_addr = fetch_empty_page_addr();
        for (int i = 0; i < 1024; i++) {
            // copy over the kernel page directory
            page_dir_addr[i] = kernel_page_dir[i];
        }

        // high memory address
        uint32_t *upper_stack = fetch_empty_page_addr();
        // low memory address
        uint32_t *lower_stack = fetch_empty_page_addr();

        uint32_t user_stack_dir_index = get_directory_index(p->user_stack);

        page_dir_addr[user_stack_dir_index] = *lower_stack;
        page_dir_addr[user_stack_dir_index + 1] = *upper_stack;

        physical_page_status[get_directory_index(*lower_stack)] = (page_status_t){
            .pinned = TRUE,
            .swap_loc = p->swap_loc,
            .pte = 0// TODO what to set here?,
        };

        p->page_directory = page_dir_addr;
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
}

uint32_t* fetch_empty_page_addr(void)
{
    // TODO - implement
    return 0;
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
