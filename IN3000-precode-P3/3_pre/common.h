/*
 * Common definitions and types.
 */
#ifndef COMMON_H
#define COMMON_H

#ifndef NULL
#define NULL ((void*) 0)
#endif

/* Physical address of the text mode display  */
#define SCREEN_ADDR ((short *) 0xb8000)

/* Function alias */
#define FUNCTION_ALIAS(alias_name, name) \
  void alias_name(void) __attribute__ ((alias (#name)))

/* Unique integers for each system call  */
enum {
  SYSCALL_YIELD,
  SYSCALL_EXIT,
  SYSCALL_GETPID,
  SYSCALL_GETPRIORITY,
  SYSCALL_SETPRIORITY,
  SYSCALL_CPUSPEED,
  SYSCALL_COUNT
};


/*
 * If the expression p fails, print the source file and line number
 * along with the text s. Then hang the os.
 * Processes should use this macro.
 */
#define ASSERT2(p, s)      		\
do {      				\
  if (!(p)) {    			\
    scrprintf(0, 0, "Assertion failure: %s", s);  \
    scrprintf(1, 0, "file: %s", __FILE__);  	\
    scrprintf(2, 0, "line: %d", __LINE__);  	\
    asm volatile ("cli");  		\
    while (1)  			\
      ;				\
  }    				\
} while(0)

/*
 * The #p tells the compiler to copy the expression p
 * into a text string and use this as an argument.
 * => If the expression fails: print the expression as a message.
 */
#define ASSERT(p) ASSERT2(p, #p)

/* Gives us the source file and line number where we decide to hang the os. */
#define HALT(s) ASSERT2(FALSE, s)

/* Typedefs of commonly used types */
typedef enum {
  FALSE, TRUE
} bool_t;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;

#endif /* !COMMON_H */
