# Deviations from the original design document
## Changes in flow
To get a clearer overview of the division of labour between the modules we have redesigned the flow diagram.  
![v2 flow diagram](DesignResources/flowV2.drawio.png)

## Changes in kernel entry
The new way of entering the kernel involves more inline assembly because a lot of the work is moved to kernel_entry_helper. This makes using the pcb struct easier.  
There, the stack is switched to "kernel mode" before invoking the correct function of scheduler.c.  
To access the syscall argument saved in ke_arg, scheduler_entry is implemented as an assembler function that calls yield or exit. This avoids the possibility of loosing the syscall argument during the switching of the stack.   