# Deviations from the original design document
## Changes in interrupt handling
There are several changes from the proposed design of the
timer interrupt entry point to the actual implementation.

First of all, the design document is mistaken about the
functionality of ``switch_to_kernel_stack``. This does
**not** check whether or not ``current_running`` is a
thread or process, nor does ``switch_to_user_stack``
perform any such check, we therefore have to check ourselves
whether ``current_running`` is a thread, and if it is then
we do not switch the stacks.

The design document does also not mention that we have to
issue an end-of-interrupt command to the programmable interrupt
controller, in order to signal that the interrupt has been handled.
This is an essential part of the flow and is needed for the PIC 
to issue more than one timer interrupt.
