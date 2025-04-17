/*
 * Implementation of the mailbox.
 * Implementation notes:
 *
 * The mailbox is protected with a lock to make sure that only
 * one process is within the queue at any time.
 *
 * It also uses condition variables to signal that more space or
 * more messages are available.
 * In other words, this code can be seen as an example of implementing a
 * producer-consumer problem with a monitor and condition variables.
 *
 * Note that this implementation only allows keys from 0 to 4
 * (key >= 0 and key < MAX_Q).
 *
 * The buffer is a circular array.
*/

#include "common.h"
#include "thread.h"
#include "mbox.h"
#include "util.h"

mbox_t Q[MAX_MBOX];


/*
 * Returns the number of bytes available in the queue
 * Note: Mailboxes with count=0 messages should have head=tail, which
 * means that we return BUFFER_SIZE bytes.
 */
static int space_available(mbox_t * q)
{
  if ((q->tail == q->head) && (q->count != 0)) {
    /* Message in the queue, but no space  */
    return 0;
  }

  if (q->tail > q->head) {
    /* Head has wrapped around  */
    return q->tail - q->head;
  }
  /* Head has a higher index than tail  */
  return q->tail + BUFFER_SIZE - q->head;
}

/* Initialize mailbox system, called by kernel on startup  */
void mbox_init(void)
{
  for (int i = 0; i < MAX_MBOX; i++) {
    mbox_t * current = &Q[i];
    current->used = 0;
    lock_init(&(current->l));
    condition_init(&(current->moreData));
    condition_init(&(current->moreSpace));
    current->count = 0;
    current->head = 0;
    current->tail = 0;
  }
}

/*
 * Open a mailbox with the key 'key'. Returns a mailbox handle which
 * must be used to identify this mailbox in the following functions
 * (parameter q).
 */
int mbox_open(int key)
{
  ASSERT2(key >= 0 && key < MAX_MBOX, "Key for mailbox must be >=0 and <MAX_MBOX");
  mbox_t* mbox = &Q[key];
  lock_acquire(&(mbox->l));
  mbox->used++;
  lock_release(&(mbox->l));
  return key;
}

/* Close the mailbox with handle q  */
int mbox_close(int q)
{
  /* after speaking with the TA it seems that "reclaiming the data
   * structure" does not mean a whole lot here
   */
  mbox_t* mbox = &Q[q];
  lock_acquire(&(mbox->l));
  mbox->used--;
  /* if (mbox->used == 0) 
   *    reclaim data struct?;
   */
  lock_release(&(mbox->l));
}

/*
 * Get number of messages (count) and number of bytes available in the
 * mailbox buffer (space). Note that the buffer is also used for
 * storing the message headers, which means that a message will take
 * MSG_T_HEADER + m->size bytes in the buffer. (MSG_T_HEADER =
 * sizeof(msg_t header))
 */
int mbox_stat(int q, int *count, int *space)
{
  mbox_t* mbox = &Q[q];
  lock_acquire(&(mbox->l));
  *count = mbox->count;
  *space = space_available(mbox);
  lock_release(&(mbox->l));
}

/* Fetch a message from queue 'q' and store it in 'm'  */
int mbox_recv(int q, msg_t * m)
{
  mbox_t* mbox = &Q[q];
  lock_acquire(&(mbox->l));

  while (mbox->count == 0) {
    condition_wait(&(mbox->l), &(mbox->moreData));
  }
  
  msg_t* msg = (msg_t *) &(mbox->buffer[mbox->tail]);
 // this MSG_SIZE(msg) is the problem I think, because simply using
 // msg.size does not work in every scenario (like end of buffer)
 // this is my proposal (that works until proc3=76 -> exc. invalid msg size)
  // int msg_size = 0;
  // for (int i = 0; i < sizeof(int); i++) {
  //   msg_size |= (mbox->buffer[(mbox->tail + i) % BUFFER_SIZE] & 0xFF) << (i * 8);
  // }
  rsprintf("Mailbox %d Attempting to copy %d bytes\n", q, MSG_SIZE(msg));
  rsprintf("Mailbox %d, msg tail is %d\n", q, mbox->tail);
  rsprintf("Mailbox %d, msg->size is %d\n", q, msg->size);
  //m->size = msg->size;
  for (int i = 0; i < MSG_SIZE(msg); i++) {
    *((char *)m + i) = mbox->buffer[(mbox->tail + i) % BUFFER_SIZE];
  } //THIS PART IS WHERE THE INVALID OPCODE HAPPENS!! when i=10528 and MSG_SIZE(msg)=131256
  rsprintf("Copied %d bytes\n", MSG_SIZE(msg));

  mbox->tail = (mbox->tail + MSG_SIZE(msg)) % BUFFER_SIZE;
  mbox->count--;
  condition_signal(&(mbox->moreSpace));

  lock_release(&(mbox->l));
}

int has_continius_int(mbox_t* q) {
  return BUFFER_SIZE - q->head >= 4;
}

/* Insert 'm' into the mailbox 'q'  */
int mbox_send(int q, msg_t * m)
{
  mbox_t* mbox = &Q[q];
  lock_acquire(&(mbox->l));
  rsprintf("Sending message with size %d in mailbox %d\n", MSG_SIZE(m), q);

  if (MSG_SIZE(m) > BUFFER_SIZE) {
    return -1; // msg too large for buffer (TODO nicer error msg)
  }

  while (space_available(mbox) < MSG_SIZE(m) || !has_continius_int(mbox)) {
    condition_wait(&(mbox->l), &(mbox->moreSpace));
  }
  rsprintf("Mailbox %d, Enough space for %d bytes with head %d and tail %d\n", q, MSG_SIZE(m), mbox->head, mbox->tail);
  rsprintf("Has continius int check is %d\n", BUFFER_SIZE - mbox->tail);
  /* write message to buffer byte for byte at head pointer */
  for (int i = 0; i < MSG_SIZE(m); i++) {
     mbox->buffer[(mbox->head + i) % BUFFER_SIZE] = *((char *)m + i);
  }

  mbox->head = (mbox->head + MSG_SIZE(m)) % BUFFER_SIZE;
  mbox->count++;
  condition_signal(&(mbox->moreData));

  lock_release(&(mbox->l));
}

int mbox_try_send(int q, msg_t * m) 
{
  mbox_t* mbox = &Q[q];

  if ((mbox->l.status == LOCKED) || (space_available(mbox) < m->size))
    return -1; // avoid block, omit keystroke

  /* write message to buffer byte for byte at head pointer */
  for (int i = 0; i < MSG_SIZE(m); i++) {
     mbox->buffer[(mbox->head + i) % BUFFER_SIZE] = *((char *)m + i);
  }
  
  mbox->head = (mbox->head + MSG_SIZE(m)) % BUFFER_SIZE;
  mbox->count++;
  condition_signal(&(mbox->moreData));
}

