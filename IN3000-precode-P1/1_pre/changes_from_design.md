# Deviations from original design document

## Deviations in bootblock
* The kernel already knows its position in memory as stated in the makefile and does not assume it is loaded at 0x0000. Therefore setting the data segment register to 0x8000 as well would lead to the kernel using the offset twice.  
To avoid this the data segment register is set to zero, so only the offset stated in the makefile is used. 

* In 4.1.2 the design document mentions that the stack will start at 0x9000 which would only be true if the kernel had a size of zero.  
In this implementation the stack base is at 0x8000+os_size+4KiB.

* The instruction to pad the assembly file itself does not work as stated in 4.1. Instead it is ```.zero 510-(.-_start)```

## Deviations in createimage
