No major changes were made from the (fairly vague) design document to our implementation

## Known issues
### pageable pages
With only 33 pages, you will not be able to load all processes including the FS testing process (5). 

### Unlinking files
Currently unlinking to delete a file only works if it is the last file in the data block
of the parent directory. This is because we rely on the size of the directory to know
when to stop reading.
With our current implementation we would therefore have to shift the directory
entries when faced with a gap after deleting.
