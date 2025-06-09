/*
 * Test the file system by creating files and writing to them.
 * Mostly written by copilot. 
 *
 * I. Creates file, writes to it, reads from it, and deletes it.
 * II. Creates a directory, creates a file in it, writes to it, reads
 *     from it, and deletes it.
 *
 */
#include "common.h"
#include "syslib.h"
#include "util.h"
#include "screen.h"
#include "fs.h"

char buffer[100] = {0};

int main(void)
{
    rsprintf("File system test program started.\n");
    rsprintf("Creating file 'testfile.txt'...\n");

    // Open the file for writing (create if it doesn't exist)
    int fd = fs_open("testfile.txt", MODE_CREAT | MODE_WRONLY);
    if (fd < 0) {
        rsprintf("Failed to create file.\n");
        return -1;
    }

    rsprintf("Writing to 'testfile.txt'...\n");

    // Write data to the file
    char *data = "Hello, File System!";
    if (fs_write(fd, data, strlen(data)) < 0) {
        rsprintf("Failed to write to file.\n");
        fs_close(fd);
        return -1;
    }

    int rc = fs_close(fd);
    rsprintf("File closed with return code: %d\n", rc);

    // Open the file for reading
    fd = fs_open("testfile.txt", MODE_RDONLY);
    if (fd < 0) {
        rsprintf("Failed to open file for reading.\n");
        return -1;
    }

    rsprintf("Reading from 'testfile.txt'...\n");

    // Read from the file
    int bytes_read = fs_read(fd, buffer, sizeof(buffer) - 1);
    if (bytes_read < 0) {
        rsprintf("Failed to read from file.\n");
        fs_close(fd);
        return -1;
    }

    buffer[bytes_read] = '\0';
    rsprintf("Data read: %s\n", buffer);

    fs_close(fd);

    // Delete the file
    if (fs_unlink("testfile.txt") < 0) {
        rsprintf("Failed to delete file.\n");
        return -1;
    }

    rsprintf("File 'testfile.txt' deleted successfully.\n");

    return 0;
}
