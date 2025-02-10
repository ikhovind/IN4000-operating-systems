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
#define ARGS "[--extended] [--vm] <bootblock> <executable-file> ..."

#define SECTOR_SIZE 512       /* USB sector size in bytes */
#define OS_SIZE_LOC 2         /* OS position within bootblock */  
#define BOOT_MEM_LOC 0x7c00   /* bootblock memory location */
#define OS_MEM_LOC 0x8000     /* kernel memory location */

uint8_t bootloader_buffer[8192];

int insert_dw_at_label(uint8_t* file, char* label, uint64_t double_word);

int read_binary_file(const char* filename, uint8_t* out_buffer, size_t* out_size);

int main(int argc, char **argv)
{
    // the .text section contains the executable code
    int long_index = 0;

    int extended_flag = 0;
    int vm_flag = 0;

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
        int opt_ret_code = getopt_long(argc, argv, "", cli_options, &long_index);
        if (opt_ret_code == -1) {
            break;
        }
        if (opt_ret_code == '?') {
            exit(1);
        }
    };

    // +1 for name of program, + 1 for 
    if (argc < extended_flag + vm_flag + 3 ) {
        printf("Too few positional arguments given, usage: %s %s\n", argv[0], ARGS);
        exit(1);
    }

    char* bootblock_name = argv[argc - 2];
    char* kernel_name = argv[argc - 1];

    if (extended_flag) {
        printf("bootblock file is: %s\n", bootblock_name);
        printf("kernel file is: %s\n", kernel_name);
    }

    size_t bootloader_file_size;

    // make output file executable
    //umask(0777);
    int rc = read_binary_file(bootblock_name, bootloader_buffer, &bootloader_file_size);
    if (rc == 0) {
        perror("Error occured when reading bootloader file\n");
        exit(1);
    }

    insert_dw_at_label(bootloader_buffer, "hala", 0);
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


int insert_dw_at_label(uint8_t* file, char* label, uint64_t double_word) {
    printf("inserting dw\n");
    Elf32_Ehdr* elf_header = (Elf32_Ehdr*) file;

    printf("File first byte is: %x\n", file[0]);
    if (elf_header->e_ident[0] == 0x7f) {
        printf("magic number matches\n");
    }
    else {
        printf("does not match: %x\n", elf_header->e_ident[0]);
    }


    Elf32_Off section_header_offset = elf_header->e_shoff;
    Elf32_Half section_name_string_table_index = elf_header->e_shstrndx;

    printf("section header offset is: %d\n", section_header_offset);

    if (section_name_string_table_index == SHN_UNDEF) {
        printf("section header name is undefined\n");
        return 0;
    }

    Elf32_Shdr* section_header_start = (Elf32_Shdr*) (file + section_header_offset);

    Elf32_Shdr* section_name_string_table = section_header_start + section_name_string_table_index;

    char* string_table = (char*)(file + section_name_string_table->sh_offset);

    Elf32_Half num_section_headers = elf_header->e_shnum;

    Elf32_Shdr* symbol_tab_section;
    Elf32_Shdr* symbol_string_table_section_header;
    for (int i = 0; i < num_section_headers; ++i) {
        // shentsize is given in bytes so need to scale it
        Elf32_Shdr* curr_section_header = section_header_start + (i * elf_header->e_shentsize / sizeof(Elf32_Shdr));
        printf("name location is: %d\n", curr_section_header->sh_name);
        printf("string table is: %s\n", string_table + curr_section_header->sh_name);

        if (curr_section_header->sh_type == SHT_SYMTAB) {
            symbol_tab_section = curr_section_header;
        }

        if (curr_section_header->sh_type == SHT_STRTAB) {
            symbol_string_table_section_header = curr_section_header;
        }
    }

    // TODO - something wrong here, it it not symbols that are printed
    char* sym_string_table = (char*)(file + symbol_string_table_section_header->sh_offset);
    for (int i = 0; i < symbol_tab_section->sh_size; i += symbol_tab_section->sh_entsize) {
        Elf32_Sym* symbol = (Elf32_Sym*) (file + symbol_tab_section->sh_offset  + i);
        printf("symbol name is: %s\n", sym_string_table + symbol->st_name);
    }


    return 1;
}
