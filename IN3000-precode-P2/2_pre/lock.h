/* lock.h
 * Best viewed with tabs set to 4 spaces.
 */
#ifdef __cplusplus
extern "C" {
#endif

#ifndef LOCK_H
  #define LOCK_H

/* Includes */
  #include  "kernel.h"

/* Constants */
enum {
  LOCKED    = 1,
  UNLOCKED  = 0
};

/* Typedefs */
typedef struct {
    uint8_t state;
    int8_t holder_id;
    pcb_t *blocked_queue;
} lock_t;

/* Prototypes */
  void lock_init(lock_t *);
  void lock_acquire(lock_t *);
  void lock_release(lock_t *);
  int IsPrime(int n);


#endif
#ifdef __cplusplus
}
#endif
