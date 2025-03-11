# Deviations from the original design document
## Changes in flow
To get a clearer overview of the division of labour between the modules we have redesigned the flow diagram.  
![v2 flow diagram](DesignResources/flowV2.drawio.png)

## Changes in initialization

### Changes to the PCB
In addition to the content of the PCB we described in the design document, the implemented PCB
also contains a ``previous`` and ``next`` pointer to other PCBs. These pointers are used in
ready and blocked queues. Each PCB also contains a ``fp_regs`` array, which is used to save
the floating point registers using the instruction ``fxsave``. The ``program counter`` element
has been renamed to ``instruction_pointer``.

### Changes to the stack layout
In order to ensure that each stack can grow to at least 8 kilobytes, we have moved the stacks further up in
memory. This was done to ensure that they do not overwrite any of the processes. Since the last process starts 
at 0x12000, we need to ensure that the first stack starts **at least** 8KB above this. We therefore start the
stacks at 0x14000 instead of 0x10000. 

## Changes in the non-preemptive scheduler

### Changes in the yield() function in scheduler.c
The ``yield()`` function has been given more responsibility in our implementation than was assumed in the
design document. In our implementation ``yield()`` is responsible for saving the state and kernel stack of both processes
and threads. It is no longer responsible moving the thread/processes to the back of the ready queue, this
is handled by the ``scheduler()`` function.

### Changes in the block() function in scheduler.c
The ``block()`` function is largely implemented as specified in our design document. It does however invoke 
``yield()`` instead of ``scheduler()`` after blocking a thread, since ``yield()`` is responsible for saving state.

### Changes in dispatching a ready thread
In the design document we claimed that when dispatching a ready thread, the ``dispatch()`` function
would jump back to the program, using the instruction pointer stored in the program counter element.
In our implementation this has been changed to jumping back to ``yield()``, which then returns back to
where ``yield()`` was invoked from. The only
time we jump directly to the a thread/process' associated code is when running the program for the first time. The responsibility
for restoring state is also moved from ``dispatch()`` to ``yield()``, as mentioned above.

## Changes in the system call interface

Most of the responsibilities of ``kernel_entry`` in the design document have been moved to ``kernel_entry_helper``.
``kernel_entry_helper`` takes care of switching from the user stack to the kernel stack, while ``kernel_entry``
is only responsible for saving the argument passed to it, and calling ``kernel_entry_helper``

We chose to move the responsibilities of ``kernel_entry`` into ``kernel_entry_helper`` because this made
it easier to access the fields in the ``pcb_t`` struct. Therefore we did not have to work with hardcoded
offsets or other hacks directly in assembly.

Another change is that ``kernel_entry_helper`` does not only invoke ``scheduler_entry`` if it has received an argument corresponding to
``yield()`` or ``exit()``. Instead it always invokes ``scheduler_entry``, and ``scheduler_entry`` simply
returns if the syscall was invalid.

## Changes when measuring the time it takes to perform a context switch
We decided to show the time both in nanoseconds as well as clock ticks because there is enough space on screen and both units have some kind of use.
Clock ticks is the abstract value that lets us compare implementations across many devices while nanoseconds gives a feel for the actual effect it has on responsiveness.  
Note, that we assumed 2000MHZ to be the frequency when calculating the nanoseconds, as specified in th1.c.  

In addition to that, the elapsed time of the last context switch is being calculated during the current one. 
This is to avoid stack issues in dispatch() during the switch to another context.

During testing we found that using any logging in the form of ``rsprintf()`` invocations during the context
switch affected the context switch time to a very large degree. We therefore
chose not to include any logging, to give a more realistic image of the actual time it takes for a context switch.

In our measurements we found that a context switch takes around 700 clock cycles and 350 nanoseconds when running directly
on the hardware in the lab. After the two
lock threads and the math thread exits, this drops down to ~660 clock cycles and ~330 nanoseconds.

When running in bochs, the claimed context switch time is around \~140 clock cycles and \~70 nanoseconds. After
the two lock theads and the math thread exits, this drops down to \~78 clock cycles and \~39 nanoseconds.
We believe that this is related to the number of clock cycles given from the ``rdtsc`` instruction in bochs
compared to directly on hardware.
