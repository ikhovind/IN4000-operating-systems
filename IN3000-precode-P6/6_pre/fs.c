#include "fs.h"

#ifdef LINUX_SIM
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#endif /* LINUX_SIM */

#include "common.h"
#include "block.h"
#include "util.h"
#include "thread.h"
#include "inode.h"
#include "superblock.h"
#include "kernel.h"
#include "fs_error.h"

#define BITMAP_ENTRIES 256

#define INODE_TABLE_ENTRIES 20


static char inode_bmap[BITMAP_ENTRIES];
static char dblk_bmap[BITMAP_ENTRIES]; // 256 inodes, each with 8 pointers to a block, 256 * 8 blocks, each bit is one block
static struct mem_superblock m_super;
static struct mem_inode inode_table[INODE_TABLE_ENTRIES];

static int get_free_entry(unsigned char *bitmap);
static int free_bitmap_entry(int entry, unsigned char *bitmap);
static inode_t name2inode(char *name);
static blknum_t ino2blk(inode_t ino);
static blknum_t idx2blk(int index);
static int load_inode(inode_t inode_num);
static short get_free_direntry_offset(blknum_t block);
static blknum_t get_block_with_room_for_direntry(inode_t inode);
static blknum_t get_block_with_direntry(inode_t inode, char* linkname, short* offset);
static void insert_default_dirs(inode_t inode, inode_t parent_inode);
static inode_t search_dir_for_name(char *name, inode_t dir_inode);

static void memcpy(void *dest, const void *src, size_t n) {
    char *d = (char *)dest;
    const char *s = (const char *)src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
}
static void memset(void *ptr, int value, size_t num) {
    char *p = (char *)ptr;
    for (size_t i = 0; i < num; i++) {
        p[i] = (char)value;
    }
}


/*
 * This function is called by the "loader_thread" after USB
 * subsystem has been initialized.
 *
 * It should check whether there is a filesystem on the
 * disk and perform the necessary operations to prepare it
 * for usage.
 */
void fs_init(void)
{
    block_init();
    
    char buf[BLOCK_SIZE] = {0};
    /*
     * Look for magic number on disk.
     * Make new FS otherwise.
     */
    ASSERT2(block_read(os_size+2, buf) == 0, "Failed to read superblock from disk during init");
    memcpy(&m_super.d_super, buf, sizeof(struct disk_superblock));
    if (m_super.d_super.magic_number != 0x69) {
        // No valid filesystem found
        fs_mkfs();
        // Re-read the superblock after creating a new filesystem
        ASSERT2(block_read(os_size+2, buf) == 0, "Failed to re-read superblock after mkfs");
        memcpy(&m_super.d_super, buf, sizeof(struct disk_superblock));
        ASSERT2(m_super.d_super.magic_number == 0x69, "Superblock magic number mismatch after mkfs");
    }

    /*
     * Prepare memory superblock and bitmaps.
     */
    m_super.dbmap = &dblk_bmap[0];
    m_super.ibmap = &inode_bmap[0];
    m_super.dirty = 0;

    // Read bitmaps from disk
    ASSERT2(block_read(os_size + SUPERBLK_SIZE + INODE_BLK_SIZE + 2, buf) == 0, "Failed to read bitmaps from disk during init");
    memcpy(m_super.ibmap, buf, sizeof(m_super.ibmap));
    memcpy(m_super.dbmap, &buf[BITMAP_ENTRIES], sizeof(m_super.dbmap));

    /*
     * Initialize the global inode table.
     * Load the root inode to the first entry.
     */
    for (int i = 0; i < INODE_TABLE_ENTRIES; i++) {
        inode_table[i].open_count = 0;
        inode_table[i].pos = 0;
        inode_table[i].dirty = 0;
        inode_table[i].inode_num = -1; // unused
    }
    struct disk_inode root_inode;
    memset(root_inode.direct, 0, sizeof(root_inode.direct));
    ASSERT2(block_read(m_super.d_super.root_inode, buf) == 0, "Failed to read root inode from disk during init");
    memcpy(&root_inode, buf, sizeof(struct disk_inode));
    inode_table[0].d_inode = root_inode;
    inode_table[0].inode_num = 0; // root inode number
    inode_table[0].open_count = 1; // root inode is always open
    // set root inode as occupied in the inode bitmap
    (((unsigned char*)m_super.ibmap)[0]) |= 0x80; // mark inode 0 as used

    

    //
    int free_block = idx2blk(get_free_entry(m_super.dbmap));
    inode_table[0].d_inode.direct[0] = free_block;
    //
    // Cannot insert default directories here, as we do not want a parent directory
    struct dirent root_dirent;
    root_dirent.inode = 0; // root inode
    root_dirent.name[0] = '.'; // root directory name
    root_dirent.name[1] = '\0'; // root directory name
    // //
    rsprintf("get_free_entry returned %d\n", free_block);
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &root_dirent, sizeof(struct dirent));
    buf[sizeof(struct dirent)] = -1;

    block_write(inode_table[0].d_inode.direct[0], buf); // write root directory entry to the first data block
}

/*
 * Make a new file system.
 * File system still needs to be initialized properly.
 *
 * The kernel_size is passed to _start(..) in kernel.c by
 * the bootloader.
 */
void fs_mkfs(void)
{
    // Buffer for writing to disk
    char buf[BLOCK_SIZE] = {0};

    /*
     * Create disk superblock and write disk.
     */
    struct disk_superblock d_super;

    d_super.ninodes = N_INODES;
    d_super.ndata_blks = FS_BLOCKS - SUPERBLK_SIZE - INODE_BLK_SIZE - 1; // 1 for bitmap block
    d_super.root_inode = os_size + SUPERBLK_SIZE + 2; // Dirent is placed in first data block
    d_super.max_filesize = 8;
    d_super.magic_number = 0x69; // Magic number for identification

    memset(buf, 0, sizeof(buf));
    memcpy(buf, &d_super, sizeof(struct disk_superblock));
    ASSERT2(block_write(os_size+2, buf) == 0, "Failed to write superblock to disk during mkfs");

    /*
     * Set up root inode on disk. 
     */
    struct disk_inode root_inode;
    root_inode.type = INTYPE_DIR;;
    root_inode.size = 0;
    root_inode.nlinks = 0;
    for (int i = 0; i < INODE_NDIRECT; i++) {
        root_inode.direct[i] = 0;
    }
    struct dirent root_dirent = {
        .inode = 0,
        .name = "/"
    };

    // Write root inode in inode block
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &root_inode, sizeof(struct disk_inode));
    ASSERT2(block_write(d_super.root_inode, buf) == 0, "Failed to write root inode to disk during mkfs");

    // Write root directory entry in the first data block
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &root_dirent, sizeof(struct dirent));
    ASSERT2(block_write(os_size + SUPERBLK_SIZE + INODE_BLK_SIZE + 3, buf) == 0, "Failed to write root directory entry to disk during mkfs");


    /*
     * Initialize the inode and data block bitmaps.
     */
    char local_inode_bmap[BITMAP_ENTRIES];
    char local_dblk_bmap[BITMAP_ENTRIES];
    // Initialize the inode bitmap
    local_inode_bmap[0] = 0x01; // Mark inode 0 as used (root inode)
    for (int i = 1; i < N_INODES; i++) {
        local_inode_bmap[i] = 0x00; // Mark all other inodes as free
    }
    for (int i = N_INODES; i < BITMAP_ENTRIES; i++) {
        local_inode_bmap[i] = 0xff; // Mark remaining entries as used
    }
    // Initialize the data block bitmap
    ASSERT(m_super.d_super.ndata_blks <= BITMAP_ENTRIES * 8); // Ensure we have enough bits for the data blocks
    for (int i = 0; i < m_super.d_super.ndata_blks; i++) {
        local_dblk_bmap[i] = 0x00; // Mark all data blocks as free
    }
    for (int i = m_super.d_super.ndata_blks; i < BITMAP_ENTRIES; i++) {
        local_dblk_bmap[i] = 0xff; // Mark remaining entries as used
    }

    memset(buf, 0, sizeof(buf));
    memcpy(buf, local_inode_bmap, sizeof(local_inode_bmap));
    memcpy(buf + BITMAP_ENTRIES, local_dblk_bmap, sizeof(local_dblk_bmap)); // 2nd half
    ASSERT2(block_write(os_size+SUPERBLK_SIZE+INODE_BLK_SIZE+2, buf) == 0, "Failed to write bitmaps to disk during mkfs");
}

int fs_open(const char *filename, int mode)
{
    // TODO - when trying to open a file named hello, the argument is given as "/hello" instead of "hello" like i expected??
    rsprintf("Looking for file: %s\n", filename);
    rsprintf("inode_t of current running is: %d\n", current_running->cwd);
    inode_t inode_num = name2inode(filename);
    if (inode_num < 0) {
        rsprintf("Error when finding inode for file: %s, error code: %d\n", filename, inode_num);
        // return whatever error message we got
        return inode_num;
    }
    int inode_table_idx = load_inode(inode_num);
    if (inode_table_idx < 0) {
        rsprintf("Problem with loading inode %d, error code: %d\n", inode_num, inode_table_idx);
        return -1;
    }

    int fd = -1;

    rsprintf("Adding dir to file descriptor table\n");
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (current_running->filedes[i].mode == MODE_UNUSED) {
            current_running->filedes[i].mode = mode;
            current_running->filedes[i].idx = inode_table_idx;
            fd = i;
            break;
        }
    }
    if (fd < 0) {
        rsprintf("No more file descriptors available\n");
        return FSE_NOMOREFDTE;
    }
    inode_table[inode_table_idx].open_count++;

    rsprintf("Opened file %s with fd %d\n", filename, fd);
    return fd;
}

int fs_close(int fd)
{
    int idx = current_running->filedes[fd].idx;
    struct mem_inode *inode = &inode_table[idx];

    inode->open_count--;

    // TODO - should this only be done if open_count is 0?
    // If so, that causes a problem with the root inode, which is always open
    inode->pos = 0; // Reset position in the inode
    if (inode->open_count == 0) {
        if (inode->dirty) {
            blknum_t inode_block = ino2blk(idx);
            int rc = block_write(inode_block, &inode->d_inode);
            if (rc != 0) {
                return rc;
            }
        }
    }

    current_running->filedes[fd].mode = MODE_UNUSED;

    return 0;
}

int fs_read(int fd, char *buffer, int size)
{
    char buf[BLOCK_SIZE] = {0};

    rsprintf("Attempting to read %d bytes from fd %d\n", size, fd);
    int idx = current_running->filedes[fd].idx;
    rsprintf("File descriptor inode index: %d\n", idx);
    struct mem_inode *inode = &inode_table[idx];

    int first_block_read = inode->pos / BLOCK_SIZE;
    int index_into_first_block = inode->pos % BLOCK_SIZE; // Calculate where to start reading in the first block
    //
    int last_block_read = (inode->pos + size) / BLOCK_SIZE;
    int last_index_into_last_block = (inode->pos + size - 1) % BLOCK_SIZE; // Calculate where to stop reading in the last block

    int total_bytes = 0;

    rsprintf("first block read: %d, index into first block: %d\n", first_block_read, index_into_first_block);
    rsprintf("last block read: %d, last index into last block: %d\n", last_block_read, last_index_into_last_block);
    for (int i = first_block_read; i <= last_block_read; i++) {
        rsprintf("direct[i]: %d\n", inode->d_inode.direct[i]);
        if (inode->d_inode.direct[i] == 0) {
            inode->pos += total_bytes;
            return total_bytes; // no more blocks to read
        }

        int num_bytes;
        if (i == first_block_read) {
            if (size < BLOCK_SIZE - index_into_first_block) {
                num_bytes = size; // Read only the remaining bytes
            } else {
                num_bytes = BLOCK_SIZE - index_into_first_block; // Read until the end of the first block
            }
            rsprintf("Reading from first block, index into first block: %d\n", index_into_first_block);
            int rc = block_read_part(inode->d_inode.direct[i], index_into_first_block, num_bytes, buf);

            rsprintf("rc code after reading first block: %d\n", rc);
            if (rc < 0) {
                return -1; // Error reading block
            }
        }
        else if (i == last_block_read) {
            num_bytes = last_index_into_last_block;
            int rc = block_read_part(inode->d_inode.direct[i], 0, last_index_into_last_block, buf);
            if (rc < 0) {
                return -1; // Error reading block
            }
        }
        else {
            num_bytes = BLOCK_SIZE; // Read the whole block
            int rc = block_read(inode->d_inode.direct[i], buf);
            if (rc < 0) {
                return -1; // Error reading block
            }
        }

        for (int j = 0; j < num_bytes; j++) {
            if (buf[j] == -1) {
                rsprintf("EOF found\n");
                inode->pos += total_bytes + j; // Update the position in the inode
                return total_bytes + j; // +j because we include what we have read so far
            }
            buffer[j] = buf[j];
        }
        buffer += num_bytes;
        total_bytes += num_bytes;
    }
    inode->pos += total_bytes; // Update the position in the inode
    return total_bytes;

}

int fs_write(int fd, char *buffer, int size)
{
    int idx = current_running->filedes[fd].idx;
    struct mem_inode *inode = &inode_table[idx];

    int num_blocks_to_write = size / BLOCK_SIZE + size % BLOCK_SIZE;

    int remaining_size = size;

    int block_counter = 0;
    
    while (remaining_size > 0) {
        blknum_t curr_block = inode->d_inode.direct[block_counter++];
        // TODO - should we instead allocate more data here? probably lol
        if (curr_block == 0) {
            return FSE_EOF;
        }
        // if we have more than one block to write, then overwrite whole block
        if (remaining_size >= BLOCK_SIZE) {
            block_write(curr_block, buffer);
            buffer += BLOCK_SIZE;
            remaining_size -= BLOCK_SIZE;
        }
        // if we have less than one block, then modify to not overwrite tail
        else {
            block_modify(curr_block, 0, buffer, remaining_size);
            remaining_size -= remaining_size;
        }
    }

    return 0;
}

/*
 * fs_lseek:
 * This function is really incorrectly named, since neither its offset
 * argument or its return value are longs (or off_t's). Also, it will
 * cause blocks to allocated if it extends the file (holes are not
 * supported in this simple filesystem).
 */
int fs_lseek(int fd, int offset, int whence)
{
    int idx = current_running->filedes[fd].idx;
    struct mem_inode *inode = &inode_table[idx];

    int num_allocated_blocks;
    for (int i = 0; i < INODE_NDIRECT; i++) {
        if (inode->d_inode.direct[i] != 0) {
            num_allocated_blocks++;
        }
    }
    int needed_blocks;

    if (whence == SEEK_SET) {
        needed_blocks = offset / BLOCK_SIZE + 1;
    } else if (whence == SEEK_CUR) {
        needed_blocks = (inode->pos + offset) / BLOCK_SIZE + 1;
    } else if (whence == SEEK_END) {
        needed_blocks = (inode->d_inode.size + offset) / BLOCK_SIZE + 1;
    } else {
        return -1; // Invalid whence value
    }

    if (needed_blocks > INODE_NDIRECT) {
        return FSE_INVALIDOFFSET;
    }

    while (num_allocated_blocks < needed_blocks) {
        inode->d_inode.direct[num_allocated_blocks] = get_free_entry(m_super.dbmap);
        num_allocated_blocks++;
    }

    if (whence == SEEK_SET) {
        inode->pos = offset;
    } else if (whence == SEEK_CUR) {
        inode->pos = inode->pos + offset;
    } else if (whence == SEEK_END) {
        inode->pos = inode->d_inode.size + offset;
    }

    return 0;
}

int fs_mkdir(char *dirname)
{
    rsprintf("Making directory: %s\n", dirname);
    // check if dirname is valid
    rsprintf("Checking if directory name already exists\n");
    inode_t inode_target = name2inode(dirname);
    if (inode_target >= 0) {
        return FSE_EXIST; // Directory already exists
    }

    rsprintf("Dir directory does not exist, proceeding to create it\n");

    // get a free entry in the data block of cwd
    inode_t cwd_inode = current_running->cwd;
    inode_t new_inode = get_free_entry(m_super.ibmap);

    struct disk_inode new_dir_inode;
    new_dir_inode.type = INTYPE_DIR;;
    new_dir_inode.size = 0;
    new_dir_inode.nlinks = 0; // this is incremented later

    for (int i = 0; i < INODE_NDIRECT; i++) {
        new_dir_inode.direct[i] = 0;
    }

    char buf[BLOCK_SIZE] = {0};

    // dont want actual pointer included, we will copy the pointer data later
    for (int i = 0; i < sizeof (struct disk_inode); i++) {
        buf[i] = ((char *)&new_dir_inode)[i];
    }
    buf[sizeof(struct disk_inode)] = -1; // mark the end of the directory entry

    int new_inode_block = ino2blk(new_inode);

    block_write(new_inode_block, buf);

    memset(buf, 0, sizeof(buf));

    // now create a new entry in the cwd inode's data blocks
    blknum_t block_with_free_space = get_block_with_room_for_direntry(cwd_inode);
    // algorhim to find a the free entry in the cwd inode's data blocks
    unsigned char data_block_offset = get_free_direntry_offset(block_with_free_space); // offset (in number of directory entries) in the block we

    rsprintf("Inode belonging to created directory: %d\n", new_inode);
    struct dirent new_entry = (struct dirent) {
        .inode = new_inode,
    };
    strcpy(new_entry.name, dirname);

    for (int i = 0; i < sizeof(struct dirent); i++) {
        buf[i] = ((char *)&new_entry)[i];
    }
    buf[sizeof(struct dirent)] = -1;

    rsprintf("writing new directory to offset %d in block %d\n", data_block_offset, block_with_free_space);

    int data_size = sizeof(struct dirent) + 1;
    // Write the new entry to the free block
    int modify_res =  block_modify(block_with_free_space, data_block_offset, buf, data_size);

    if (modify_res < 0) {
        return FSE_ADDDIR; // Could not add directory entry
    }

    int new_inode_table_idx = load_inode(new_inode);
    // increment target inode's nlinks
    inode_table[new_inode_table_idx].d_inode.nlinks++;

    insert_default_dirs(new_inode, cwd_inode);

    return 1;
}

int fs_chdir(char *path)
{
    rsprintf("Changing directory to: %s\n", path);
    inode_t new_dir = name2inode(path);
    rsprintf("New directory inode: %d\n", new_dir);
    int cwd_inode_idx    = load_inode(current_running->cwd);
    int target_inode_idx = load_inode(new_dir);
    rsprintf("cwd inode idx: %d, target inode idx: %d\n", cwd_inode_idx, target_inode_idx);

    if (new_dir < 0) {
        // return whatever error code we got
        return new_dir;
    }
    rsprintf("inode of new directory: %d\n", new_dir);
    inode_table[cwd_inode_idx].open_count--;
    inode_table[target_inode_idx].open_count++;

    current_running->cwd = new_dir;
    return 0;
}

int fs_rmdir(char *path)
{
    inode_t inode_idx = name2inode(path);
    load_inode(inode_idx);

    if (inode_idx < 0) {
        return inode_idx;
    }

    struct mem_inode inode = inode_table[inode_idx];

    if (inode.d_inode.type != INTYPE_DIR) {
        return FSE_DIRISFILE;
    }

    // TODO - do we need to check open count?
    // I assume so, so we do not remove working directories of other processes
    if (inode.open_count > 0) {
        return -1;
    }


    // check if any of the direct blocks are set in the data bitmap
    // to see if the directory has any entries
    for (int i = 0; i < INODE_NDIRECT; i++) {
        blknum_t curr_blk = inode.d_inode.direct[i];
        if (curr_blk >= 0 && dblk_bmap[curr_blk]) {
            return FSE_DNOTEMPTY;
        }
    }

    if (inode.d_inode.nlinks > 0) {
        // TODO, can you link to a directory, could this if statement ever be the case?
        return -1;
    }

    // set this to mark it as free in the global inode table
    inode.inode_num = -1;

    // return here just in case we get an error
    return free_bitmap_entry(inode_idx, inode_bmap);
}

int fs_link(char *linkname, char *filename)
{
    rsprintf("attempting to link %s to %s\n", linkname, filename);
    inode_t inode_target = name2inode(filename);
    if (inode_target < 0) {
        return FSE_NOTEXIST; // No such file
    }
    load_inode(inode_target);

    // Check if linkname already exists
    inode_t inode_link = name2inode(linkname);
    if (inode_link >= 0) {
        return FSE_EXIST; // Link already exists
    }

    // get a free entry in the data block of cwd
    inode_t cwd_inode = current_running->cwd;
    struct mem_inode *cwd = &inode_table[cwd_inode];
    
    blknum_t block_with_free_space = get_block_with_room_for_direntry(cwd_inode);
    // algorhim to find a the free entry in the cwd inode's data blocks
    unsigned char data_block_offset = get_free_direntry_offset(block_with_free_space); // offset (in number of directory entries) in the block we


    struct dirent new_entry = (struct dirent) {
        .inode = inode_target,
        .name = linkname[0],
    };

    // +1 for null terminator, -1 since the first char is included in sizeof
    int data_size = sizeof(struct dirent) + strlen(linkname);

    // Write the new entry to the free block
    int modify_res =  block_modify(block_with_free_space, data_block_offset * sizeof(struct dirent), &new_entry, data_size);

    if (modify_res < 0) {
        return FSE_ADDDIR; // Could not add directory entry
    }

    // increment target inode's nlinks
    inode_table[inode_target].d_inode.nlinks++;
    
    return 1;
}

int fs_unlink(char *linkname)
{
    // find and load target into memory
    inode_t inode_target = name2inode(linkname);
    if (inode_target < 0) {
        return FSE_NOTEXIST; // No such file
    }
    load_inode(inode_target);

    inode_t cwd_inode = current_running->cwd;
    struct mem_inode *cwd = &inode_table[cwd_inode];
    
    short data_block_offset;
    blknum_t block_with_direntry = get_block_with_direntry(cwd_inode, linkname, &data_block_offset);

    // +1 for null terminator, -1 since the first char is included in sizeof
    int data_size = sizeof(struct dirent) + strlen(linkname);
    int zero_buffer[MAX_FILENAME_LEN + sizeof(struct dirent)] = {0}; // buffer to write zeroes

    // Write the new entry to the free block
    int modify_res =  block_modify(block_with_direntry, data_block_offset, &zero_buffer, data_size);

    if (modify_res < 0) {
        return FSE_ADDDIR; // Could not remove link
    }

    // if offset is zero, we know that we removed the last entry and should mark it as free
    if (data_block_offset == 0) {
        // If the first entry was removed, we need to free the block
        // Free the data block in the bitmap
        if (free_bitmap_entry(block_with_direntry, m_super.dbmap) < 0) {
            return FSE_BITMAP; // Bitmap error
        }
        // // Also set the direct pointer to zero in the inode
        for (int i = 0; i < INODE_NDIRECT; i++) {
            if (inode_table[inode_target].d_inode.direct[i] == block_with_direntry) {
                inode_table[inode_target].d_inode.direct[i] = 0;
                break;
            }
        }
    }

    // increment target inode's nlinks
    inode_table[inode_target].d_inode.nlinks--;

    if (inode_table[inode_target].d_inode.nlinks == 0) {
        // If nlinks is zero, we can free the inode and its data blocks
        // Free the inode entry in the inode bitmap
        if (free_bitmap_entry(inode_target, m_super.ibmap) < 0) {
            return FSE_BITMAP; // Bitmap error
        }
        // Free the data blocks used by this inode
        for (int i = 0; i < INODE_NDIRECT; i++) {
            if (inode_table[inode_target].d_inode.direct[i] != 0) {
                if (free_bitmap_entry(inode_table[inode_target].d_inode.direct[i], m_super.dbmap) < 0) {
                    return FSE_BITMAP; // Bitmap error
                }
            }
        }
    }
    
    return 1;
}


int fs_stat(int fd, char *buffer)
{
    int idx = current_running->filedes[fd].idx;
    struct mem_inode desired_indode = inode_table[idx];

    buffer[0] = desired_indode.d_inode.type;
    // Where fs_stat is used they expect 'refs' to be a single byte?
    buffer[1] = desired_indode.d_inode.nlinks & 0xff;
    buffer[2] = (desired_indode.d_inode.size >> 8) & 0xff; // size high byte
    buffer[3] = desired_indode.d_inode.size & 0xff; // size low byte


    return 1;
}

/*
 * Helper functions for the system calls
 */

/*
 * get_free_entry:
 *
 * Search the given bitmap for the first zero bit.  If an entry is
 * found it is set to one and the entry number is returned.  Returns
 * -1 if all entrys in the bitmap are set.
 */
static int get_free_entry(unsigned char *bitmap)
{
    int i;

    /* Seach for a free entry */
    for (i = 0; i < BITMAP_ENTRIES / 8; i++) {
        if (bitmap[i] == 0xff)          /* All taken */
            continue;
        if ((bitmap[i] & 0x80) == 0) {  /* msb */
            bitmap[i] |= 0x80;
            return i * 8;
        } else if ((bitmap[i] & 0x40) == 0) {
            bitmap[i] |= 0x40;
            return i * 8 + 1;
        } else if ((bitmap[i] & 0x20) == 0) {
            bitmap[i] |= 0x20;
            return i * 8 + 2;
        } else if ((bitmap[i] & 0x10) == 0) {
            bitmap[i] |= 0x10;
            return i * 8 + 3;
        } else if ((bitmap[i] & 0x08) == 0) {
            bitmap[i] |= 0x08;
            return i * 8 + 4;
        } else if ((bitmap[i] & 0x04) == 0) {
            bitmap[i] |= 0x04;
            return i * 8 + 5;
        } else if ((bitmap[i] & 0x02) == 0) {
            bitmap[i] |= 0x02;
            return i * 8 + 6;
        } else if ((bitmap[i] & 0x01) == 0) { /* lsb */
            bitmap[i] |= 0x01;
            return i * 8 + 7;
        }
    }
    return -1;
}

/*
 * free_bitmap_entry:
 *
 * Free a bitmap entry, if the entry is not found -1 is returned, otherwise zero.
 * Note that this function does not check if the bitmap entry was used (freeing
 * an unused entry has no effect).
 */
static int free_bitmap_entry(int entry, unsigned char *bitmap)
{
    unsigned char *bme;

    if (entry >= BITMAP_ENTRIES)
        return -1;

    bme = &bitmap[entry / 8];

    switch (entry % 8) {
    case 0:
        *bme &= ~0x80;
        break;
    case 1:
        *bme &= ~0x40;
        break;
    case 2:
        *bme &= ~0x20;
        break;
    case 3:
        *bme &= ~0x10;
        break;
    case 4:
        *bme &= ~0x08;
        break;
    case 5:
        *bme &= ~0x04;
        break;
    case 6:
        *bme &= ~0x02;
        break;
    case 7:
        *bme &= ~0x01;
        break;
    }

    return 0;
}


#define INODES_PER_BLOCK (BLOCK_SIZE / sizeof(struct disk_inode))
/*
 * ino2blk:
 * Returns the filesystem block (block number relative to the super
 * block) corresponding to the inode number passed.
 */
static blknum_t ino2blk(inode_t ino)
{
    if (ino < 0 || ino >= N_INODES) {
        return (blknum_t)-1; // Invalid inode number
    }
    return ino/INODES_PER_BLOCK + 1;

}

/*
 * idx2blk:
 * Returns the filesystem block (block number relative to the super
 * block) corresponding to the data block index passed.
 */
static blknum_t idx2blk(int index)
{
    if (index < 0 || index >= m_super.d_super.ndata_blks) {
        return (blknum_t)-1; // Invalid index
    }
    return index + SUPERBLK_SIZE + INODE_BLK_SIZE + 1; // +1 is bitmap block
}

static inode_t search_dir_for_name(char *name, inode_t dir_inode)
{
    rsprintf("Searching for name: %s in directory inode: %d\n", name, dir_inode);
    // Load the directory inode
    int dir_idx = load_inode(dir_inode);
    rsprintf("Loaded directory inode index: %d\n", dir_idx);
    if (dir_idx < 0) {
        return dir_idx; // Error loading inode
    }

    // Iterate through the direct blocks of the directory inode
    for (int i = 0; i < INODE_NDIRECT; i++) {
        blknum_t block_num = inode_table[dir_idx].d_inode.direct[i];
        if (block_num == 0) {
            continue; // No more blocks to check
        }
        char buf[BLOCK_SIZE];
        block_read(block_num, buf);

        // Check each directory entry in the block
        for (int j = 0; j < BLOCK_SIZE / sizeof(struct dirent); j++) {
            struct dirent *entry = (struct dirent *)(buf + j * sizeof(struct dirent));
            if (same_string(name, entry->name)) {
                return entry->inode; // Found the inode for the name
            }
        }
    }
    rsprintf("Name %s not found in directory inode %d\n", name, dir_inode);
    return FSE_INVALIDNAME; // Name not found in directory
}

/*
 * name2inode:
 * Parses a file name and returns the corresponding inode number. If
 * the file cannot be found, -1 is returned.
 */
static inode_t name2inode(char *name)
{
    rsprintf("Resolving absolute path: %s\n", name);
    char buf[MAX_FILENAME_LEN];
    int num_levels = 0;
    inode_t inode_num = FSE_INVALIDNAME;

    if (name[0] == '/') {
        inode_num = 0; // Start from root directory
        if (name[1] == '\0') {
            return 0; // Root directory
        }
        num_levels = 1;
        name++;
    }
    else {
        inode_num = search_dir_for_name(name, current_running->cwd);
    }
    for (int i = 0; i < strlen(name); i++) {
        if (name[i] == '/') {
            num_levels++;
        }
    }
    // handle nested directories
    for (int i = 0; i < num_levels; i++) {
        // Copy the next directory name into buf
        int j = 0;
        // isolate the current directory or filename
        while (name[j] != '/' && name[j] != '\0') {
            buf[j] = name[j];
            j++;
        }
        buf[j] = '\0'; // Null-terminate the string

        // Find the inode for this directory /file
        inode_num = search_dir_for_name(buf, inode_num);
        if (inode_num < 0) {
            return inode_num; // Error finding directory
        }

        // Move to the next part of the path 
        name += j;
        if (*name == '/') {
            name++; // Skip the '/'
        }
    }
    return inode_num;
}


static short get_free_direntry_offset(blknum_t block) {
    // iterate through the block, and find a
    // spot with free space for a direntry (all bits are zero)
    rsprintf("Looking for offset in block %d\n", block);
    char buf[BLOCK_SIZE];

    block_read(block, buf);
    for (int i = 0; i < BLOCK_SIZE; i++) {
        if (buf[i] == -1) {
            return i; // Return the offset in bytes
        }
    }
    return 0;
}

static blknum_t get_block_with_room_for_direntry(inode_t inode) {
    // iterate through 'directs' of inode, and 
    // load each of them, then check for a free space the size
    // of a direntry
    int inode_idx = load_inode(inode);
    for (int i = 0; i < INODE_NDIRECT; i++) {
        
        blknum_t block = inode_table[inode_idx].d_inode.direct[i];
        if (block == 0) {
            // We have reached the end of the allocated blocks, need to allocate a new one
            block = idx2blk(get_free_entry(m_super.dbmap));
            inode_table[inode_idx].d_inode.direct[i] = block;
        }
        char buf[BLOCK_SIZE];
        block_read(block, buf);
        // Check for a free space in the block
        for (int j = 0; j < BLOCK_SIZE / sizeof(struct dirent); j++) {
            char is_free = 1; // Assume the entry is free
            for (int k = 0; k < sizeof(struct dirent); k++) {
                if (buf[j * sizeof(struct dirent) + k]) {
                    is_free = 0; // Found a non-zero byte, entry is not free
                    break;
                }
            }
            if (is_free) {
                // We found a free entry, return the block number
                return block;
            }
        }
    }
    return -1;
}

static blknum_t get_block_with_direntry(inode_t inode, char* linkname, short* offset) {
    // iterate through 'directs' of inode, and
    // until we find a direntry matching the linkname

    for (int i = 0; i < INODE_NDIRECT; i++) {
        blknum_t block = inode_table[load_inode(inode)].d_inode.direct[i];
        if (block == 0) {
            return -1; // No more blocks to check
        }
        char buf[BLOCK_SIZE];
        block_read(block, buf);
        // Check for a matching entry in the block
        for (int j = 0; j < BLOCK_SIZE / sizeof(struct dirent); j++) {
            struct dirent *entry = (struct dirent *)(buf + j * sizeof(struct dirent));
            if (same_string(linkname, entry->name)) {
                *offset = j * sizeof(struct dirent); // Return the offset in bytes
                return block;
            }
        }
    }
    return -1;
}

static int load_inode(inode_t inode_num) {
    // if it hasn't been loaded we need to load it
    blknum_t inode_blk = ino2blk(inode_num);
    for (int i = 0; i < INODE_TABLE_ENTRIES; i++) {
        if (inode_table[i].inode_num == inode_num) {
            // already loaded
            return i;
        }
    }

    for (int i = 0; i < INODE_TABLE_ENTRIES; i++) {
        if (inode_table[i].inode_num == -1) {
            char buf[BLOCK_SIZE];
            block_read(inode_blk, buf); // only one inode per buffer, right?

            struct disk_inode disk_inode = *((struct disk_inode*) buf);

            inode_table[i] = (struct mem_inode) {
                .inode_num = inode_num,
                .pos = 0,
                .dirty = 0,
                .d_inode = disk_inode,
                .open_count = 0, // we are just loading it, not opening (yet)
            };
            return i;
        }
    }
    return -1;
}

static void insert_default_dirs(inode_t inode, inode_t parent_inode) {
    char buf[BLOCK_SIZE] = {0};
    for (int i = 0; i < 2; i++) {
        memset(buf, 0, sizeof(buf));
        struct dirent curr_dir;
        if (i == 0) {
            curr_dir.inode = inode; // root inode
            curr_dir.name[0] = '.'; // root directory name
            curr_dir.name[1] = '\0'; // root directory name
        }
        else {
            curr_dir.inode = parent_inode; // root inode
            curr_dir.name[0] = '.'; // root directory name
            curr_dir.name[1] = '.'; // root directory name
            curr_dir.name[2] = '\0'; // root directory name
        }

        // now create a new entry in the cwd inode's data blocks
        blknum_t block_with_free_space = get_block_with_room_for_direntry(inode);
        // algorhim to find a the free entry in the cwd inode's data blocks
        unsigned char data_block_offset = get_free_direntry_offset(block_with_free_space); // offset (in number of directory entries) in the block we
        rsprintf("block with free space: %d, data block offset: %d\n", block_with_free_space, data_block_offset);

        memcpy(buf, &curr_dir, sizeof(struct dirent));

        buf[sizeof(struct dirent)] = -1;

        
        // char buf2[BLOCK_SIZE];
        // block_read(block_with_free_space, buf2);
        //
        // for(int j = 0; j < 100; j++) {
        //     rsprintf("buf2[%d]: %d\n", j, buf2[j]);
        // }


        int data_size = sizeof(struct dirent) + 1; // +1 for null terminator
        // Write the new entry to the free block
        int modify_res =  block_modify(block_with_free_space, data_block_offset, buf, data_size);
        rsprintf("modify result after inserting default dirs: %d\n", modify_res);
    }

}
