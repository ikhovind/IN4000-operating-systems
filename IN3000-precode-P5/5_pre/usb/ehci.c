#include "../memory.h"
#include "../thread.h"
#include "allocator.h"
#include "error.h"
#include "asyncq.h"
#include "pci.h"
#include "ehci.h"
#include "ehci_pci.h"
#include "usb_hub.h"
#include "debug.h"

/* =============================================================================
 * Welcome to the Extended Host Controller Interface (aka. USB2) driver.
 *
 * If you for any reason want to understand anything of this driver, you must at
 * a minimum have made yourself familiar with these two documents from Intel:
 *
 * - Enhanced Host Controller Interface Specification for Universal Serial Bus
 * - Intel 82801EB (ICH5) Enhanced Host Controller Interface (EHCI),
 *   Programmers Reference Manual
 *
 * The driver isn't perfect, and neither is the hardware. Bugs may be present
 * and unexpected errors may happen.
 *
 * TODO:
 *   - Improve synchronization.
 *   - Use interrupts instead of busy waiting to determine when a transfer is
 *     complete.
 *   - Implement some sort of stress test.
 *
 * ========================================================================== */

DEBUG_NAME("EHCI");

static lock_t ehci_lock;

// The number of transfer descriptors to allocate on the stack. For now, this
// is left at 1 TD, since we never read more than one block at a time in our
// OS.
#define STACK_QTDS 1

/*
 * Functions to read from and write to the memory mapped EHCI registers
 *
 * These registers *must* be accessed as a DWORD, a 4-byte value, according to
 * the EHCI PRM. No read or write shall be done using anything else but these
 * functions, otherwise unexpected or undefined behavior may occur.
 */

uint8_t
ehci_read8(uint8_t *address, uint32_t offset)
{
    return *(volatile uint32_t *)(address + offset);
}

uint16_t
ehci_read16(uint8_t *address, uint32_t offset)
{
    return *(volatile uint32_t *)(address + offset);
}

uint32_t
ehci_read32(uint8_t *address, uint32_t offset)
{
    return *(volatile uint32_t *)(address + offset);
}

void
ehci_write32(uint8_t *address, uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(address + offset) = value;
}

/* Print a (minimally) useful error message and halt the operating system if the
 * driver fails for whatever reason.
 */
static void terminate_with_error(const char *msg)
{
    clear_screen(0, 0, 80, 25);

    scrprintf(4, 0, "Error: %s", msg);
    scrprintf(6, 0, "The USB driver encountered a fatal error.");
    scrprintf(8, 0, "Try restarting the machine, or use a different USB mass storage device.");
    scrprintf(10, 0, "If it works most of the time it is probably nothing to worry about,");
    scrprintf(11, 0, "but double-check your code and make sure everything is correct.");
    scrprintf(13, 0, "If you can accurately and reliably reproduce the error,");
    scrprintf(14, 0, "and you're sure that your code is correct, send an email to the course admin.");
    scrprintf(15, 0, "Be sure to explain in detail how to reproduce the issue.");

    HALT("Fatal USB error");
}

#if 0
static void print_qtd(struct qTD *qtd) {
    char a, h, d, b, x, m, s, p;

    a = (qtd->token & EHCI_STATUS_ACTIVE)      ? 'A' : 'a';
    h = (qtd->token & EHCI_STATUS_HALTED)      ? 'H' : 'h';
    d = (qtd->token & EHCI_STATUS_DATA_BUFFER) ? 'D' : 'd';
    b = (qtd->token & EHCI_STATUS_BABBLE)      ? 'B' : 'b';
    x = (qtd->token & EHCI_STATUS_XACTERR)     ? 'X' : 'x';
    m = (qtd->token & EHCI_STATUS_MISS_UF)     ? 'M' : 'm';
    s = (qtd->token & EHCI_STATUS_SPLIT)       ? 'S' : 's';
    p = (qtd->token & EHCI_STATUS_PING)        ? 'P' : 'p';

    DEBUG("  qTD 0x%x  next: 0x%x  alt: 0x%x", qtd, qtd->next, qtd->next_alt);
    DEBUG("  DT: %d  size: %d  pid: %d",
          (qtd->token >> EHCI_TD_DATA_TOGGLE_OFFSET) & 1,
          (qtd->token >> EHCI_TD_TOTAL_SIZE_OFFSET) & 0x7fff,
          (qtd->token >> 8) & 3
          );
    DEBUG("  buf[0]: 0x%x  buf[1]: 0x%x", qtd->buffer[0], qtd->buffer[1]);
    DEBUG("  %c %c %c %c %c %c %c %c", a, h, d, b, x, m, s, p);
}
#endif

/* Free allocated memory for the given queue head. Uses the doorbell
 * mechanism described in the EHCI spec.
 */
void free_qhead(struct ehci *eh, struct qHead *qh) {
    uint32_t usbcmd, usbsts;

    // Unlink the Queue Head
    qh->prev->next_head = qh->next_head;

    // Ring the doorbell
    usbcmd = ehci_read32(eh->operational_register, EHCI_OPREG_USBCMD);

    // The async schedule should be enabled at this point. Setting the
    // "Interrupt on Async Advance" bit when the schedule is disabled yields
    // undefined results.
    ASSERT(usbcmd & EHCI_USBCMD_ASYNCENABLE);

    // Issue an interrupt on next advance of the asynchronous list
    usbcmd |= EHCI_USBCMD_INTERASYNCADV;
    ehci_write32(eh->operational_register, EHCI_OPREG_USBCMD, usbcmd);

    // Wait for host controller to answer the doorbell.
    // It replies by setting the EHCI_USBSTS_ASYNCADVANCE bit.
    usbsts = ehci_read32(eh->operational_register, EHCI_OPREG_USBSTS);
    for (int i = 0; i < 10000; ++i) {
        if ((usbsts & EHCI_USBSTS_ASYNCADVANCE) == EHCI_USBSTS_ASYNCADVANCE) {
            break;
        }
        ms_delay(1);
        usbsts = ehci_read32(eh->operational_register, EHCI_OPREG_USBSTS);
    }

    if ((usbsts & EHCI_USBSTS_ASYNCADVANCE) == 0) {
        // If you end up here, the EHCI Host Controller has become stuck for
        // some reason. This should normally not happen. If it happens
        // repeatedly, contact the course administrator.
        // DEBUG("NO ASYNC ADVANCE");
        // ASSERT(0);
        terminate_with_error("Async Advance is stuck");
    }

    // Wait for host controller to clear the "Interrupt on Async Advance" bit.
    // Not strictly necessary, but a good sanity check.
    usbcmd = ehci_read32(eh->operational_register, EHCI_OPREG_USBCMD);
    for (int i = 0; i < 10000; ++i) {
        if ((usbcmd & EHCI_USBCMD_INTERASYNCADV) == 0)
            break;
        ms_delay(1);
        usbcmd = ehci_read32(eh->operational_register, 0x0);
    }

    if ((usbcmd & EHCI_USBCMD_INTERASYNCADV) == EHCI_USBCMD_INTERASYNCADV) {
        // If you end up here, the EHCI Host Controller has become stuck for
        // some reason. This should normally not happen. If it happens
        // repeatedly, contact the course administrator.
        // DEBUG("IoAAD IS STUCK");
        // ASSERT(0);
        terminate_with_error("Interrupt on Async Advance bit is stuck");
    }

    // Clear the interrupt status flag. This is done by writing a 1 to that bit.
    // That's right, you write a 1 for the bit to become 0.
    usbsts = ehci_read32(eh->operational_register, EHCI_OPREG_USBSTS);
    usbsts |= EHCI_USBSTS_ASYNCADVANCE;
    ehci_write32(eh->operational_register, EHCI_OPREG_USBSTS, usbsts);

    // We may now modify the unlinked Queue Head safely, as the Host Controller
    // no longer has any references to it. Since we do not need it anymore, we
    // just free it.
    kfree(qh);
}

/*
 * A very simple implementation of asynchronous transfers using the EHCI
 * controller.
 * -> It only supports USB 2.0 reads/writes.
 * -> Only one transmission is executed at a time.
 *
 * When the EHCI async queue is not being read or written to by (implicit use)
 * of this function, there is always a single element in the EHCI async queue.
 * This element is inactive, has its H-bit set, and only serves to keep the
 * async traversal active.
 *
 * When this function is called (usually as part of ehci_read/write/setup), the
 * driver simply claims a queue lock to prevent race conditions in the form of
 * concurrent operations on the queue. The lock is held until the function
 * completes its work, with or without errors.
 *
 * In order to perform the requested operation, a single queue head is
 * allocated and initialized. Subsequently, a transfer descriptor is created to
 * perform the full transfer of 'size' bytes. One descriptor can transfer five
 * pages, or around 20 kB.
 *
 * The newly allocated queue head pointing to the transfer descriptor is
 * inserted into asynchronous queue. Then, the function simply performs busy
 * waiting for some period of time to determine when the transfer is complete.
 *
 * When the transfer is complete, the status of the transfer is checked. If the
 * Halted-bit is set, then the host controller terminated the transfer for some
 * reason.
 *
 * If the transfer did not succeed within 10 seconds, then it is considered a
 * critical error in this implementation of the driver.
 *
 * If the transfer completes successfully (Active-bit=0, Halted-bit=0),
 * then the queue head is freed and the number of bytes transferred is returned
 * to the caller. Finally, the lock is released.
 */
static int ehci_read_write(struct usb_pipe *pipe, int pid, int size, char *data)
{
    // const char *pid_str;

    // DEBUG("Entering %s", __func__);
    struct ehci *eh = pipe->udev->hc;

    switch (pid) {
    case EHCI_PID_IN:
        pid = 1;
        // pid_str = "IN";
        break;
    case EHCI_PID_OUT:
        pid = 0;
        // pid_str = "OUT";
        break;
    case EHCI_PID_SETUP:
        pid = 2;
        // pid_str = "SETUP";
        break;
    default:
        DEBUG("Unknown PID %d", pid);
        ASSERT(0);
        break;
    }

    // DEBUG("pid=%s  size=%d  data=0x%x", pid_str, size, data);

    // A qTD must not span a 4K boundary.
    // We align it to 32-byte boundaries, since this will also line it up with 4K
    // boundaries. We have to move it at most 31 bytes to ensure this.
    uint8_t tdbuffer[sizeof(struct qTD) * STACK_QTDS + 31];

    struct qTD *tds = (void*)(((uint32_t)tdbuffer + 31) & ~31);
    volatile struct qTD *td = tds;

    bzero((char*)tds, sizeof(struct qTD) * STACK_QTDS);

    td->next = 1;
    td->next_alt = 1;
    td->token =
        (size << EHCI_TD_TOTAL_SIZE_OFFSET) | // Bytes to transfer
        (1 << EHCI_TD_CERR_OFFSET) | // Max no. of errors
        // (1 << EHCI_TD_IOC_OFFSET) | // Interrupt on complete
        (pipe->toggle_bit << EHCI_TD_DATA_TOGGLE_OFFSET) |
        (pid << EHCI_TD_PID_OFFSET)  | // IN token
        EHCI_STATUS_ACTIVE;   // ACTIVE

    pipe->toggle_bit ^= 1; // flip it

    /*
    uint32_t *buffer = (uint32_t*)&td->buffer;
    for (uint32_t bufptr = (uint32_t)data; bufptr < (uint32_t)data + size; bufptr = (bufptr + 4096) & ~4095) {
        DEBUG("buffer: %d = %d", buffer, bufptr);
        *(buffer++) = bufptr;
    }
    */
    td->buffer[0] = (uint32_t)data;
    td->buffer[1] = ((uint32_t)data + 4096) & ~4095;
    td->buffer[2] = ((uint32_t)data + 2*4096) & ~4095;
    td->buffer[3] = ((uint32_t)data + 3*4096) & ~4095;
    td->buffer[4] = ((uint32_t)data + 4*4096) & ~4095;

    struct qHead *qh = kzalloc_align(sizeof(*qh), 0x20);
    bzero((char*)qh, sizeof(struct qHead));

    // Construct a new queue head
    qh->endpoint_characteristics =
        (15 << EHCI_QH_RL_OFFSET) | // ?
        (1 << EHCI_QH_DTC_OFFSET) | // Use qTD toggle bit
        (pipe->max_packet_size << EHCI_QH_MAX_PACKET_SIZE_OFFSET) |
        (2 << EHCI_QH_EPS_OFFSET) | // Endpoint speed, High-speed
        (pipe->ep_address << EHCI_QH_ENDPT_OFFSET) |  // Endpoint address
        (pipe->udev->address);

    // Three transactions per microframe.
    // All other fields left to 0.
    qh->endpoint_capabilities = (3 << 30);

    // Use the transfer descriptor set up above, with no alternative TD.
    qh->next_qtd = (uint32_t)tds;
    qh->next_alt_qtd = 1;

    // Prevent the compiler from reordering any operations across this line.
    __asm__ __volatile__("": : :"memory");

    // TODO: Locking may not be necessary here.
    lock_acquire(&ehci_lock);

    // Link the new queue head to the queue head already in the async list.
    // The PRM specifies how to do this.
    qh->next_head = eh->qh->next_head;
    qh->prev = eh->qh;
    ((struct qHead*)qh->next_head)->prev = qh;
    //Add the queue head to the list and set the correct header type.
    eh->qh->next_head = (uint32_t)qh | (0x01 << 1);

    td = tds;
    for (int i = 0; i < 10000; i++) {
        // Wait for the transfer descriptor to become inactive
        if ((td->token & EHCI_STATUS_ACTIVE) == 0)
            break;
        yield();
        ms_delay(1);
    }

    // Read the toggle bit from the overlay.
    pipe->toggle_bit = (qh->status >> EHCI_TD_DATA_TOGGLE_OFFSET) & 1;

    if ((qh->status & EHCI_STATUS_HALTED) == EHCI_STATUS_HALTED) {
        terminate_with_error("Transfer descriptor was halted");
    }

    if ((qh->status & EHCI_STATUS_ACTIVE) == EHCI_STATUS_ACTIVE) {
        terminate_with_error("Transfer did not complete in a timely manner");
    }

    free_qhead(eh, qh);

    lock_release(&ehci_lock);

    return size;
}

/* Standard read, write and setup EHCI functions */
static int ehci_read(struct usb_pipe *pipe, int size, char *data) {
    // DEBUG("    Entered ehci_read()");
    return ehci_read_write(pipe, EHCI_PID_IN, size, data);
}

static int ehci_write(struct usb_pipe *pipe, int size, char *data) {
    // DEBUG("    Entered ehci_write()");
    return ehci_read_write(pipe, EHCI_PID_OUT, size, data);
}

static int ehci_setup(struct usb_pipe *pipe, struct usb_dev_setup_request *data) {
    return ehci_read_write(pipe, EHCI_PID_SETUP, 8, (char*)data);
}

/* This function just checks the connected bit of the
 * associated portsc register. The port connection change
 * status bit is left unchecked.
 *
 * If
 *  -> the port number doesn't exist
 *  -> the EHCI controller does not own the port
 *  this function will
 * return "status disconnected".
 *
 * Might have to implement some nicer return codes.
 */
enum port_status_e ehci_port_status(struct usb_hub *uhub, int port_number) {
    struct ehci *eh = (struct ehci *)uhub->hc;

    uint8_t port_status = ehci_read32(eh->operational_register,
            EHCI_OPREG_PORTSC + (4 * port_number));

    if (port_status & 1) {
        if (port_status & EHCI_PTC_POWNER) {
            // DEBUG("PORT %d is connected, but not high-speed", port_number);
            return USB_PORT_DISCONNECTED;
        }
        // DEBUG("PORT %d IS connected", port_number);
        return USB_PORT_CONNECTED;
    } else {
        // DEBUG("PORT %d is not connected", port_number);
        return USB_PORT_DISCONNECTED;
    }
}

/*
 * This is a very crude mechanism for assigning an address number to a device.
 * A bitmap would have been better.
 */
static uint8_t ehci_get_address(struct usb_dev *udev) {
    (void)udev;
    // DEBUG("ehci_get_address");
    static uint8_t addr = 1;
    uint8_t a = addr;
    addr += 1;

    return a;
}

/*
 * Disables a host controller port.
 */
int ehci_port_disable(struct usb_hub *uhub, int port_number) {
    struct ehci *eh = (struct ehci *)uhub->hc;

    // TODO: Check against port count

    uint8_t port_status = ehci_read32(eh->operational_register,
            EHCI_OPREG_PORTSC + (4 * port_number));

    DEBUG("PORT %d status: 0x%x", port_number, port_status);
    DEBUG("Disabling port %d", port_number);

    if ((port_status & EHCI_PORTSC_PORTENABLE) == 0) {
        return 0;
    }

    port_status |= EHCI_PORTSC_PORTENABLE;

    ehci_write32(eh->operational_register,
            EHCI_OPREG_PORTSC + (4 * port_number), port_status);

    do {
        port_status = ehci_read32(eh->operational_register,
                EHCI_OPREG_PORTSC + (4 * port_number));
    } while (port_status & (1 << 2));

    DEBUG("Port %d was disabled", port_number);

    return 0;
}

/*
 * This function resets the requested port of the EHCI
 * controller as part of device initialization or recovery
 * operations.
 *
 * This function should be called by USB driver when it
 * detects a port status change (PORT_STATUS_CONNECTED). USB
 * driver can detect this using the ehci_port_status(..) call.
 *
 * EHCI driver needs to determine the port speed of the
 * connected device (USB 1.x or 2.0). If a USB 1.x device is
 * detected, EHCI driver will perform port handover to
 * companion (UHCI) controller. If a 2.0 device is detected,
 * EHCI controller will complete device reset by claiming
 * ownership of device and returning a success value to USB
 * driver.
 *
 * For full (USB 1.x) or high speed (2.0) devices, EHCI
 * driver will perform unconditional device reset in order
 * to complete device speed detection.
 */
int ehci_port_reset(struct usb_hub *uhub, int port_number) {
    int rc = 0;
    struct ehci *eh = (struct ehci *)uhub->hc;

    uint32_t portsc = ehci_read32(eh->operational_register,
            EHCI_OPREG_PORTSC + (4 * port_number));

    // Check line status
    if (EHCI_PORTSC_LINESTATUS(portsc) == 0x01) { // (portsc >> 10) & 0x3
        DEBUG("    Low-speed device, releasing ownership");

        // Release the port so that UHCI can use it.
        portsc |= EHCI_PORTSC_PORTOWNER;
        ehci_write32(eh->operational_register,
                EHCI_OPREG_PORTSC + (4 * port_number), portsc);

        rc = -1;
    } else {
        DEBUG("    Full/High-speed device, resetting");

        /*
         * The length of this critical section is excruciating.
         * Thankfully it only happens when a USB device is connected.
         *
         * TODO: Do we actually need it? No other context modifies this.
         */
        // enter_critical();

        portsc |= EHCI_PORTSC_PORTRESET;
        portsc &= ~EHCI_PORTSC_PORTENABLE;
        ehci_write32(eh->operational_register,
                EHCI_OPREG_PORTSC + (4 * port_number), portsc);

        ms_delay(500);

        portsc = ehci_read32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number));
        portsc &= ~EHCI_PORTSC_PORTRESET;
        ehci_write32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number), portsc);

        ms_delay(50);

        // Wait for the reset bit on the port to be cleared
        portsc = ehci_read32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number));
        while (portsc & EHCI_PORTSC_PORTRESET) {
            ms_delay(100);
            portsc = ehci_read32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number));
        }

        portsc = ehci_read32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number));

        if (portsc & EHCI_PORTSC_PORTRESET) {
            /*
            DEBUG("Failed to reset port %d, reset operation did not complete", port_number);
            rc = -1;
            goto done;
            */
            terminate_with_error("Failed to reset USB port");
        }

        if (portsc & EHCI_PORTSC_PORTENABLE) {
            DEBUG("    High-speed device");
        } else {
            DEBUG("    Full speed device");

            // Release ownership
            portsc |= EHCI_PORTSC_PORTOWNER; // EHCI_PORTOWN
            ehci_write32(eh->operational_register, EHCI_OPREG_PORTSC + (4 * port_number), portsc);
        }

// done:
        // leave_critical();
        return rc;
    }

    return rc;
}

/*
 * Caller should check for negative return value
 */
enum usb_speed_class_e ehci_port_speed(struct usb_hub *uhub, int port) {
    (void)uhub;
    (void)port;

    // struct ehci *eh = (struct ehci *)uhub->hc;
    // TODO: Check ownership bit!
    return USB_HS_DEV;
}

static int ehci_register_interrupt_h(struct usb_interrupt *ui) {
    (void)ui;
    return -1;
}

/*
 * Hub operations.
 */
struct usb_hub_ops ehci_hub_ops = {
    .port_speed = ehci_port_speed,
    .port_reset = ehci_port_reset,
    .port_status = ehci_port_status,
    .port_disable = ehci_port_disable
};

/*
 * Host controller operations.
 */
struct usb_hc_ops ehci_hc_ops = {
    .read = ehci_read,
    .write = ehci_write,
    .setup = ehci_setup,
    .get_next_addr = ehci_get_address,
    .register_interrupt_h = ehci_register_interrupt_h
};

#if 0
// Keep in mind that PCI devices share interrupts. This function may be called
// even if the Host Controller itself did not generate an interrupt.
void ehci_handle_interrupt(struct ehci *eh) {

    uint32_t usbsts = ehci_read32(eh->operational_register, EHCI_OPREG_USBSTS); // USBSTS
    DEBUG("Interrupt, %d", usbsts);

    // According to the Linux source, some controllers dislike having the frame
    // rollover bit remain 1, so clear that as well.
    usbsts &= eh->enabled_interrupts | EHCI_INT_FRAMROLLEN;

    // Acknowledge the interrupts by writing 1 to the acknowledged bits.
    ehci_write32(eh->operational_register, EHCI_OPREG_USBSTS, usbsts);

    if (usbsts & (1 << 5)) {
        DEBUG("ASYNC ADVANCE interrupt");
    }

    if (usbsts & (1 << 4)) {
        DEBUG("Host system error interrupt");

        ASSERT2(0, "USB Host system error interrupt");
    }

    if (usbsts & (1 << 3)) {
        // This happens regularly on most host controllers anyway...
        // DEBUG("Frame list rollover interrupt");
    }

    if (usbsts & (1 << 2)) {
        DEBUG("Port status change interrupt");
    }

    if (usbsts & (1 << 1)) {
        DEBUG("USB Error interrupt");

        ASSERT2(0, "USB error interrupt");
    }

    if (usbsts & 1) {
        DEBUG("USB interrupt");
    }
}
#endif

/*
 * EHCI controller device initialization routine.
 *
 * This function is called once for all EHCI controllers
 * detected during PCI device enumeration at OS boot.
 *
 */
int ehci_init(volatile struct ehci *eh) {
    struct usb_hub *ehci_hub;

    // terminate_with_error("Test");

    lock_init(&ehci_lock);

    void *register_base_addr =
        (void*)(pci_read_dev_reg32(eh->pci, EHCI_PCIREG_BASE) & 0xffffff00);

    DEBUG("\tRegister base address: 0x%x", register_base_addr);

    // The capability register is at the PCI register base address
    uint8_t *capability_register = (uint8_t*) register_base_addr;
    DEBUG("\tCapability register address: 0x%x [%x]",
          capability_register,
          ehci_read32(capability_register, 0)
          );

    eh->capability_register = capability_register;

    // The length of the capability register is found in the first 8 bits
    uint8_t length = ehci_read8(capability_register, 0x00); // EHCI_CAPLENGTH
    DEBUG("\tEHCI_CAPLENGTH: %d", length);

    // The operational register follows the capability register
    uint8_t *operational_register = capability_register + length;
    DEBUG("\tOperational register address: 0x%x", operational_register);

    eh->operational_register = operational_register;

    uint16_t extended_capability_offset = ehci_read16(capability_register, 0x09);

    // uint8_t* legacy_support_offset  = capability_register + extended_capability_offset;

    // Step 1: Claim ownership of the EHCI host controller
    while (extended_capability_offset != 0) {
        DEBUG("Extended_capability_offset %x", extended_capability_offset);

        uint32_t usb_legacy_support = pci_read_dev_reg32(eh->pci, extended_capability_offset);
        DEBUG("usb_legacy_support %x", usb_legacy_support);

        // Check if this extended register is a legacy support register
        if ((usb_legacy_support & 0xff) == 0x1) {
            // Check if the BIOS ownership semaphore is set
            if ((usb_legacy_support >> 16) & 1) {
                DEBUG("Host controller is owned by BIOS, claiming ownership");
                // ms_delay(1000);

                // Write the OS ownership semaphore bit in this PCI register to claim ownership
                pci_write_dev_reg32(eh->pci, extended_capability_offset,
                                    usb_legacy_support | (1 << 24));

                for (int i = 0; i < 100; ++i) {
                    usb_legacy_support = pci_read_dev_reg32(eh->pci, extended_capability_offset);

                    // Check if the BIOS ownership semaphore has been cleared
                    if (((usb_legacy_support >> 16) & 1) == 0)
                        break;

                    ms_delay(50);
                }

                // Check if the BIOS ownership semaphore has been cleared
                if (((usb_legacy_support >> 16) & 1) == 0) {
                    DEBUG("Successfully claimed ownership");
                    // ms_delay(1000);
                } else {
                    DEBUG("Unable to claim ownership");
                    // ASSERT(0);
                    terminate_with_error("Unable to claim ownership of USB controller from BIOS.");
                }

                // Force BIOS ownership bit off
                pci_write_dev_reg32(eh->pci, extended_capability_offset, usb_legacy_support & ~(1 << 16));

                // Disable SMIs
                pci_write_dev_reg32(eh->pci, extended_capability_offset + 4, 0);

            } else {
                DEBUG("Host controller is not owned by BIOS");
            }
        } else {
            DEBUG("Register is not a legacy support register, ignoring");
        }

        extended_capability_offset = (usb_legacy_support >> 8) & 0xff;
    }

    // Step 2: Post-OS init

    uint32_t usbcmd, usbsts;

    DEBUG("Reset sequence start");
    DEBUG("... Halting");

    // Stop the controller
    usbcmd = ehci_read32(operational_register, EHCI_OPREG_USBCMD);
    usbcmd &= ~1;
    ehci_write32(operational_register, EHCI_OPREG_USBCMD, usbcmd);

    DEBUG("... Waiting for host controller to stop");

    usbsts = ehci_read32(operational_register, EHCI_OPREG_USBSTS);
    for (int i = 0; i < 100; ++i) {
        if ((usbsts & EHCI_USBSTS_HCHALTED) == EHCI_USBSTS_HCHALTED) // EHCI_USBSTS_HCHALTED
            break;
        ms_delay(100);
        usbsts = ehci_read32(operational_register, EHCI_OPREG_USBSTS); // USBSTS
    }

    if ((usbsts & EHCI_USBSTS_HCHALTED) != EHCI_USBSTS_HCHALTED) { // EHCI_USBSTS_HCHALTED
        DEBUG("Failed to stop EHCI controller");
        ASSERT(0);
    }

    DEBUG("... Resetting");

    // Reset the controller
    ehci_write32(operational_register, EHCI_OPREG_USBCMD, EHCI_USBCMD_HCRESET); // USBCMD, EHCI_USBCMD_HCRESET

    DEBUG("... Waiting for host controller to restart");

    usbcmd = ehci_read32(operational_register, EHCI_OPREG_USBCMD); // USBCMD
    for (int i = 0; i < 100; ++i) {
        if ((usbcmd & EHCI_USBCMD_HCRESET) == 0)
            break;
        ms_delay(100);
        usbcmd = ehci_read32(operational_register, EHCI_OPREG_USBCMD); // USBCMD
    }

    DEBUG("... Done");

    if ((usbcmd & EHCI_USBCMD_HCRESET) == EHCI_USBCMD_HCRESET) { // EHCI_USBCMD_HCRESET
        DEBUG("Failed to reset EHCI controller");
        ASSERT(0);
    } else {
        DEBUG("EHCI controller successfully reset");
    }

    // We don't use 64-bit addresses, so just write 0 to this register
    ehci_write32(operational_register, EHCI_OPREG_CTRLDSSEG, 0); // CTRLDSSEGMENT

#if 1
    // Disable all interrupts
    ehci_write32(operational_register, 0x8, 0); // USBINTR
#else
    /* TODO: The doorbell mechanism must be revised before we can enable
     * the async advance interrupt, since the interrupt acknowledgement
     * will clear the bit we're spin-waiting on.
     */
    eh->enabled_interrupts =
        // EHCI_INT_ASYNCADVEN |
        EHCI_INT_HOSTERREN |
        // EHCI_INT_PORTCHNGEN |
        EHCI_INT_USBERREN |
        // EHCI_INT_USBINTEN |
        0;

    // Enable some interrupts
    ehci_write32(operational_register, 0x8, eh->enabled_interrupts); // USBINTR
#endif

    uint32_t structural_params = ehci_read32(capability_register, 0x4);
    int port_count = (structural_params) & 0xF;
    DEBUG("Port count: %d", port_count);
    DEBUG("Ports per USB1.x CC: %d", (structural_params >> 8) & 0xF);
    DEBUG("No. of USB1.x CC: %d", (structural_params >> 12) & 0xF);
    DEBUG("Debug port: %d", (structural_params >> 20) & 0xF);

    struct qHead *queue_head;
    queue_head = kzalloc_align(sizeof(*queue_head), 0x20);
    bzero((char*)queue_head, sizeof(*queue_head));

    DEBUG("QH: 0x%x", queue_head);

    // Set up queue head fields
    // Horizontal pointer, Type == Async Queue Head
    queue_head->next_head = ((uint32_t)queue_head | (0x01 << 1));
    queue_head->status = QTD_STATUS_HALTED;
    queue_head->endpoint_characteristics = (1 << 15); // Head of reclamation list
    queue_head->prev = queue_head;

    DEBUG("QH: 0x%x", queue_head->next_head);

    eh->qh = queue_head;

    // Write async list addr
    ehci_write32(eh->operational_register, EHCI_OPREG_ASYNCLISTADR, (uint32_t)queue_head);

    // Set the interrupt threshold, even if we don't use interrupts
    // This determines the maximum rate at which interrupts will be fired.
    usbcmd = ehci_read32(operational_register, EHCI_OPREG_USBCMD); // USBCMD
    usbcmd |= (0x08 << 16); // Set interrupt threshold, 0x8=at most every ms.
    usbcmd |= EHCI_USBCMD_ASYNCENABLE; // Activate async schedule
    usbcmd |= EHCI_USBCMD_RUNSTOP; // Start running
    ehci_write32(operational_register, EHCI_OPREG_USBCMD, usbcmd);

    // Last step - set config flag
    uint32_t config = ehci_read32(eh->operational_register, EHCI_OPREG_CONFIGFLAG);
    config |= 1;
    ehci_write32(eh->operational_register, EHCI_OPREG_CONFIGFLAG, config);

    DEBUG("ehci_init finished");

    static char hub_name[] = "EHCI_HUB0";

    /* Initialise root hub */
    struct usb_hub_reg root_hub = {
        .name = hub_name,
        .hc = (void *)eh,
        .hc_ops = &ehci_hc_ops,
        .hub = (void *)eh,
        .hub_ops = &ehci_hub_ops,
        .port_count = port_count
    };

    ehci_hub = usb_hub_init(&root_hub);

    if (ehci_hub == NULL)
        return ERR_NO_MEM;

    hub_name[8]++;

    return 0;
}

