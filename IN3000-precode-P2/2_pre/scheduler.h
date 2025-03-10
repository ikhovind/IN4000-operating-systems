/* scheduler.h
 * Best viewed with tabs set to 4 spaces.
 */
#ifndef SCHEDULER_H
  #define SCHEDULER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes */
  #include  "common.h"
  #include  "kernel.h"

/* Constants */
// enum {
//   STATUS_FIRST_TIME  = 0,
//   STATUS_READY,
//   STATUS_BLOCKED,
//   STATUS_EXITED
// };
//
typedef enum {
    EAX,
    EBX,
    ECX,
    EDX,
    ESP,
    EBP,
} general_register_t;


/* Prototypes */

/* Calls scheduler to run the 'next' process */
  void  yield(void);

  void read_register(general_register_t reg, uint32_t* value);

  void write_register(general_register_t reg, uint32_t value);

/* Save context and kernel stack, before calling scheduler (in entry.S) */
  void  scheduler_entry(void);

/* Figure out which process should be next to run, and remove current process
 * from the ready queue if the process has exited or is blocked (ie,
 * cr->status == STATUS_BLOCKED or cr->status == STATUS_EXITED).
 */
  void  scheduler(void);
/* Dispatch next process */
  void  dispatch(void);


/* Set status = STATUS_EXITED and call scheduler_entry() which will remove the
 * job from the ready queue and pick next process to run.
 */
#ifndef TESTING
    void exit(void);
#endif
#ifdef TESTING
    void testing_exit(void);
#endif

/* Remove current running from ready queue and insert it into 'q'.
 */
  void  block(pcb_t **q);

/* Move first process in 'q' into the ready queue
 */
  void  unblock(pcb_t **q);

#ifdef __cplusplus
}
#endif
#endif

/* Variable to store the start time of the current context switch.
 * Will be used to measure the total time a context switch takes.
 */
extern uint64_t context_switch_start;
extern uint64_t context_switch_end;
