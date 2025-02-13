#include <assert.h>
#include <elf.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <getopt.h>

#define IMAGE_FILE "image"
#define ARGS "[--extended] [--vm] <bootloader> <executable-file> ..."

#define SECTOR_SIZE 512       /* USB sector size in bytes */
#define OS_SIZE_LOC 2         /* OS position within bootloader */
#define BOOT_MEM_LOC 0x7c00   /* bootloader memory location */
#define OS_MEM_LOC 0x8000     /* kernel memory location */

uint8_t bootloader_buffer[8192];
uint8_t kernel_buffer[8192];
uint8_t output_buffer[8192];

// Set based on command line flags given
int extended_flag = 0;
int vm_flag = 0;

/**
 * Get the offset of a label in an ELF file
 *
 * @param file The ELF file
 * @param label The label to search for
 * @return The offset of the label in bytes, -1 if not found
 */
int get_offset_of_label(uint8_t* file, char* label);

/**
 * Get the offset and size of a section in an ELF file
 *
 * @param file The ELF file
 * @param section_name The name of the section to search for
 * @param section_size Output parameter for the size of the section
 * @return The offset of the section in bytes, -1 if not found
 */
int get_span_of_section_with_name(uint8_t* file, char* section_name, int* section_size);

/**
 * Copy a span of bytes from one byte array (binary file) into another
 *
 * @param file The array to copy from
 * @param output The array to copy to
 * @param offset The file offset to start copying from
 * @param size The number of bytes to copy
 */
void copy_span_to_output(uint8_t* file, uint8_t* output, int offset, int size);

/**
 * Insert a double word into a byte array at a given offset (little endian)
 *
 * @param file The array to insert into
 * @param double_word The double word to insert
 * @param offset The byte offset in the array to insert the double word
 */
void insert_dw_at_offset(uint8_t* file, uint32_t double_word, int offset);

/**
 * Write a buffer to a binary file
 *
 * @param filename The name of the file to write
 * @param buffer The buffer to write to the file
 * @param size The size of the buffer in bytes
 * @return 1 if successful, 0 if an error occurred
 */
int write_binary_file(const char* filename, uint8_t* buffer, size_t size);

/**
 * Read a binary file into a buffer
 *
 * @param filename The name of the file to read
 * @param out_buffer The buffer to read the file into
 * @param out_size Output parameter for the size of the file
 * @return 1 if successful, 0 if an error occurred
 */
int read_binary_file(const char* filename, uint8_t* out_buffer, size_t* out_size);

/**
 * Pad a buffer with zeroes
 *
 * @param buffer The buffer to pad
 * @param size output parameter, containing the current size on input and the padded size on output
 */
void pad_buffer(uint8_t* buffer, int* size);

int main(int argc, char **argv)
{
    int bootloader_text_section_size, kernel_text_section_size, kernel_data_section_size;
    size_t bootloader_file_size, kernel_file_size;
    int rc;


    struct option cli_options[] = {
        {
            .name = "extended",
            .has_arg = 0,
            .flag = &extended_flag,
            .val = 1
        },
        {
            .name = "vm",
            .has_arg = 0,
            .flag = &vm_flag,
            .val = 1
        },
        {
            0
        }
    };
    while(1) {
        int opt_ret_code = getopt_long(argc, argv, "", cli_options, 0);
        if (opt_ret_code == -1) {
            break;
        }
        if (opt_ret_code == '?') {
            perror("Error parsing command line arguments\n");
            exit(1);
        }
    };

    // Check if the number of positional arguments is correct
    // minimum is "./createimage bootloader kernel" => 3, and add 1 for any optional flags given
    if (argc < extended_flag + vm_flag + 3 ) {
        printf("Too few positional arguments given, usage: %s %s\n", argv[0], ARGS);
        exit(1);
    }

    char* bootloader_name = argv[argc - 2];
    char* kernel_name = argv[argc - 1];

    if (extended_flag) {
        printf("%s: bootloader file is: %s\n", argv[0], bootloader_name);
        printf("%s: kernel file is: %s\n", argv[0], kernel_name);
    }

    if (extended_flag) {
        printf("%s: Handling kernel file\n", argv[0]);
    }

    rc = read_binary_file(kernel_name, kernel_buffer, &kernel_file_size);
    if (rc == 0) {
        perror("Error occured when reading kernel file\n");
        exit(1);
    }

    int kernel_text_section_offset = get_span_of_section_with_name(kernel_buffer, ".text", &kernel_text_section_size);
    if (kernel_text_section_offset == -1) {
        perror("Could not find kernel text section\n");
        exit(1);
    }

    int kernel_data_section_offset = get_span_of_section_with_name(kernel_buffer, ".data", &kernel_data_section_size);
    if (kernel_data_section_offset == -1) {
        perror("Could not find kernel data section\n");
        exit(1);
    }

    int kernel_binary_size = kernel_text_section_size + kernel_data_section_size;

    if (extended_flag) {
        printf("    Kernel text section size: %d\n", kernel_text_section_size);
        printf("    Kernel data section size is: %d\n", kernel_data_section_size);
    }

    if (extended_flag) {
        printf("    Inserting kernel text section to combined binary at offset: %d\n", SECTOR_SIZE);
    }
    copy_span_to_output(kernel_buffer, output_buffer + SECTOR_SIZE, kernel_text_section_offset, kernel_text_section_size);
    // Place the data section after the text section
    //
    if (extended_flag) {
        printf("    Inserting kernel data section to combined binary at offset: %d\n", SECTOR_SIZE + kernel_text_section_size);
    }
    copy_span_to_output(kernel_buffer, output_buffer + SECTOR_SIZE + kernel_text_section_size, kernel_data_section_offset, kernel_data_section_size);

    if (extended_flag) {
        printf("    The size of the kernel in the combined binary before padding is: %d\n", kernel_binary_size);
    }

    pad_buffer(output_buffer + SECTOR_SIZE, &kernel_binary_size);

    if (extended_flag) {
        printf("    The size of the kernel in the combined binary after padding is: %d\n", kernel_binary_size);
    }
    if (extended_flag) {
        printf("%s: finished handling kernel file\n", argv[0]);
        printf("%s: Handling bootloader file\n", argv[0]);
    }

    rc = read_binary_file(bootloader_name, bootloader_buffer, &bootloader_file_size);
    if (rc == 0) {
        perror("Error occured when reading bootloader file\n");
        exit(1);
    }

    int label_offset = get_offset_of_label(bootloader_buffer, "os_size");
    if (label_offset == -1) {
        perror("Could not find label os_size\n");
        exit(1);
    }

    if (extended_flag) {
        printf("    os_size label is at offset: %d\n", label_offset);
        printf("    Inserting kernel size of: %d sectors\n", kernel_binary_size / SECTOR_SIZE);
    }
    insert_dw_at_offset(bootloader_buffer, kernel_binary_size / SECTOR_SIZE, label_offset);

    int bootloader_text_section_offset = get_span_of_section_with_name(bootloader_buffer, ".text", &bootloader_text_section_size);

    if (bootloader_text_section_offset == -1) {
        perror("Could not find bootloader text section\n");
        exit(1);
    }

    if (bootloader_buffer[bootloader_text_section_offset + 510] != 0x55 || bootloader_buffer[bootloader_text_section_offset + 511] != 0xAA) {
        perror("ERROR: The bootloader text section does not end with the correct magic number\n");
        exit(1);
    }

    if (extended_flag) {
        printf("    Bootloader text section size is: %d\n", bootloader_text_section_size);
    }

    if (bootloader_text_section_size % SECTOR_SIZE != 0) {
        perror("ERROR: The bootloader text section size is not a multiple of 512, "
                "the bootloader must pad itself\n");
        exit(1);
    }

    if (extended_flag) {
        printf("    Inserting bootloader text section to combined binary at offset: 0\n");
    }
    copy_span_to_output(bootloader_buffer, output_buffer, bootloader_text_section_offset, bootloader_text_section_size);


    if (extended_flag) {
        printf("%s: finished handling bootloader file\n", argv[0]);
    }
    write_binary_file("image", output_buffer, kernel_binary_size + bootloader_text_section_size);
    printf("%s: Finished writing combined binary to 'image', total size is: %d\n", argv[0], kernel_binary_size + bootloader_text_section_size);

    return 0;
}

int read_binary_file(const char* filename, uint8_t* out_buffer, size_t* out_size) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        perror("Failed to open file");
        return 0;
    }

    // Move the file pointer to the end to determine the file size
    fseek(file, 0, SEEK_END);
    size_t file_size = ftell(file);
    rewind(file);

    // Read the entire file into the buffer
    if (fread(out_buffer, sizeof(char), file_size, file) != file_size) {
        perror("Failed to read the complete file");
        fclose(file);
        return 0;
    }

    // Close the file as we no longer need it
    fclose(file);

    // Set the output size
    *out_size = file_size;
    return 1;
}

int get_offset_of_label(uint8_t* file, char* label) {
    Elf32_Ehdr* elf_header = (Elf32_Ehdr*) file;

    Elf32_Off section_header_offset = elf_header->e_shoff;
    Elf32_Half section_name_string_table_index = elf_header->e_shstrndx;

    if (section_name_string_table_index == SHN_UNDEF) {
        printf("Could not find section name string table\n");
        return 0;
    }

    Elf32_Shdr* section_header_start = (Elf32_Shdr*) (file + section_header_offset);

    Elf32_Shdr* section_name_string_table = section_header_start + section_name_string_table_index;

    char* section_string_table = (char*)(file + section_name_string_table->sh_offset);

    Elf32_Half num_section_headers = elf_header->e_shnum;

    Elf32_Shdr* symbol_table_header;
    Elf32_Shdr* symbol_string_table_header;
    for (int i = 0; i < num_section_headers; ++i) {
        // shentsize is given in bytes so need to scale it
        Elf32_Shdr* curr_section_header = section_header_start + (i * elf_header->e_shentsize / sizeof(Elf32_Shdr));

        // Find this to iterate thorugh the symbols
        if (curr_section_header->sh_type == SHT_SYMTAB) {
            symbol_table_header = curr_section_header;
        }

        // Find this to get the names of the symbols
        if (strcmp(section_string_table + curr_section_header->sh_name, ".strtab") == 0) {
            symbol_string_table_header = curr_section_header;
        }
    }

    char* symbol_string_table = (char*)(file + symbol_string_table_header->sh_offset);

    // Iterate through the symbols to find the one matching the label
    Elf32_Sym* symbol = (Elf32_Sym*) (file + symbol_table_header->sh_offset);
    for (int i = 0; i < (symbol_table_header->sh_size / symbol_table_header->sh_entsize); ++i) {
        if (strcmp(symbol_string_table + symbol->st_name, label) == 0) {
            Elf32_Shdr* label_section_header = section_header_start + (symbol->st_shndx * elf_header->e_shentsize / sizeof(Elf32_Shdr));

            if (extended_flag) {
                printf("    Found label at offset: %d\n", label_section_header->sh_offset + symbol->st_value);
            }

            return label_section_header->sh_offset + symbol->st_value;
        }
        symbol++;
    }

    if (extended_flag) {
        printf("Could not find label %s\n", label);
    }

    return -1;
}


int get_span_of_section_with_name(uint8_t* file, char* section_name, int* section_size) {
    Elf32_Ehdr* elf_header = (Elf32_Ehdr*) file;

    Elf32_Off section_header_offset = elf_header->e_shoff;
    Elf32_Half section_name_string_table_index = elf_header->e_shstrndx;


    if (section_name_string_table_index == SHN_UNDEF) {
        printf("Could not find section name string table\n");
        return -1;
    }

    Elf32_Shdr* section_header_start = (Elf32_Shdr*) (file + section_header_offset);

    Elf32_Shdr* section_name_string_table = section_header_start + section_name_string_table_index;

    char* section_string_table = (char*)(file + section_name_string_table->sh_offset);

    Elf32_Half num_section_headers = elf_header->e_shnum;
    for (int i = 0; i < num_section_headers; ++i) {
        // shentsize is given in bytes so need to scale it
        Elf32_Shdr* curr_section_header = section_header_start + (i * elf_header->e_shentsize / sizeof(Elf32_Shdr));
        if (strcmp(section_string_table + curr_section_header->sh_name, section_name) == 0) {
            if (extended_flag) {
                printf("    Found section %s at offset: 0x%X\n", section_name, curr_section_header->sh_offset);
            }
            *section_size = curr_section_header->sh_size;
            return curr_section_header->sh_offset;
        }
    }
    if (extended_flag) {
        printf("Could not find section %s\n", section_name);
    }
    return -1;
}

int write_binary_file(const char* filename, uint8_t* buffer, size_t size) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        perror("Failed to open file");
        return 0;
    }

    if (fwrite(buffer, sizeof(char), size, file) != size) {
        perror("Failed to write the complete file");
        fclose(file);
        return 0;
    }

    fclose(file);
    return 1;
}

void copy_span_to_output(uint8_t* file, uint8_t* output, int offset, int size) {
    for (int i = 0; i < size; ++i) {
        output[i] = file[offset + i];
    }
}

void insert_dw_at_offset(uint8_t* file, uint32_t double_word, int offset) {
    file[offset] = double_word & 0xff;
    file[offset + 1] = (double_word >> 8) & 0xff;
    file[offset + 2] = (double_word >> 16) & 0xff;
    file[offset + 3] = (double_word >> 24) & 0xff;
}

void pad_buffer(uint8_t* buffer, int* size) {
    if (*size % SECTOR_SIZE != 0) {
        int pad_amount = (SECTOR_SIZE - (*size % SECTOR_SIZE));
        for (int i = *size; i < *size + pad_amount; ++i) {
            buffer[i] = 0;
        }
        *size += pad_amount;
    }
}
