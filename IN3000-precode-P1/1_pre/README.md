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

* In section 4.2 we state that the createimage
tool will be responsible for writing the image
to a USB drive. This is wrong as there is a separate
step in the Makefile utilizing the `dd` utility to
perform this write. In section 4.2.3 we
state correctly that the createimage tool will
**not** write to USB. We failed to spot the
error in section 4.2 when proofreading the document.

* We assumed that we only needed to extract the ``.text`` section
from the kernel binary. When inspecting the output image we saw
that it was missing the strings it was supposed to output.
By using ``readelf`` we were able to find that the missing strings were
located in the data section, and that the data missing when using our
implementation perfectly matched the size of the data section. We
could then simply reuse the function used to copy the ``.text`` section
and copy the ``.data`` section as well.

* When it comes to how to find the location of ``os_size`` in the ELF file
we did not include how to find the symbol string table. When implementing
we realized we had to compare the name of the section header to ``.strtab`` instead
of comparing the type to ``SHT_STRTAB``, which was the first attempt made.
This is because there can be several string tables, but only one with the correct
name.

* We did not realize that the os_size was supposed to contain the size of the
kernel in 512-byte sectors, and we assumed instead that it would be the size
in bytes, although this was not written explicitly in the design document.
