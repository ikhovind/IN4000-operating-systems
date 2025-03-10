# Deviations from the original design document
## Changes in flow
To get a clearer overview of the division of labour between the modules we have redesigned the flow diagram.  
![v2 flow diagram](DesignResources/flowV2.drawio.png)

## Changes in kernel entry
The new way of entering the kernel involves more inline assembly because a lot of the work is moved to kernel_entry_helper. This makes using the pcb struct easier.  
There, the stack is switched to "kernel mode" before invoking the correct function of scheduler.c.  
To access the syscall argument saved in ke_arg, scheduler_entry is implemented as an assembler function that calls yield or exit. This avoids the possibility of loosing the syscall argument during the switching of the stack.   

## Modified stack layout
Stack now begins at 0x14000 instead of 0x10000 because this area should be preserved for proc1 and proc2 code.  
It avoids overwriting the instructions when the stack grows too much.

## Changes when measuring the time it takes to perform a context switch
We decided to show the time both in microseconds as well as clock ticks because there is enough space on screen and both units have some kind of use. Clock ticks is the abstract value that lets us compare implementations across many devices while microseconds gives a feel for the actual effect it has on responsiveness.  
Note, that we used 2000MHZ as the frequency, as provided in th1.c.  

In addition to that, the elapsed time of the last context switch is being calculated during the current one. 
This is to avoid stack issues in dispatch() during the switch to another context.