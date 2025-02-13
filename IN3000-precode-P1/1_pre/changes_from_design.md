# Deviations from original design document

This document is meant to show the deviations between the design document and
the actual implementation of the code. These
deviations are primarily caused by wrong assumptions
made in when creating our design document. We
will therefore document **which** wrong assumptions
were made, as well as why they were made. We will
then describe the correct solution, and what 
effect this has had on our final implementation.

## Deviations in bootblock
* The kernel already knows its position in memory as stated in the makefile and does not assume it is loaded at 0x0000. Therefore setting the data segment register to 0x8000 as well would lead to the kernel using the offset twice.  
To avoid this the data segment register is set to zero, so only the offset stated in the makefile is used. 

* In 4.1.2 the design document mentions that the stack will start at 0x9000 which would only be true if the kernel had a size of zero.  
In this implementation the stack base is at 0x8000+os_size+4KiB.

* The instruction to pad the assembly file itself does not work as stated in 4.1. Instead it is ```.zero 510-(.-_start)```

## Deviations in createimage
There were relatively few deviations from the 
design document in the createimage tool. The most 
prominent ones were:

In section 4.2 we state that the createimage
tool will be responseible for writing the image
to a USB drive. This is wrong as there is a separate
step in the Makefile utilizing the `dd` utility to 
perform this write. This assumption was made due to
a misunderstanding by the group. In section 4.2.3 weL
have written correctly that the createimage tool will
**not** write to USB, however we failed to spot the 
comment in section 4.2 when proofreading the document,
causing the wrong assumption to be included.

The largest error in the createimage section of the design
document was that we only needed to extract the ``.text`` section
from the kernel binary. This assumption was made as we thought we
would only need to include the executable code, and would not need
to make use for storing any strings or similar data structures. We
found out that this was a problem when testing the output of the dummy
kernel handed out together with the assigment. It did not write the
expected output to the screen correctly. When inspecting the
generated binary, we saw that a lot of data included when using
``createimage.given`` was not included when using our implementation.
By using ``readelf`` we were able to find that the missing strings were
located in the data section, and that the data missing when using our
implementation perfectly matched the size of the data section. We
could then simply reuse the function used to copy the ``.text`` section
and copy the ``.data`` section as well.

We did not include how to find the symbol string table.

We are not looking for ``.symtab``, instead looking for the type ``SHT_SYMTAB``.
This is not functionally different.

We did not realize that the os_size was supposed to contain the size of the
kernel in 512-byte sectors, and we assumed instead that it would be the size
in bytes, although this was not written explicitly in the design document.



