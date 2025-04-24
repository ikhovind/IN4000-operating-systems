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
