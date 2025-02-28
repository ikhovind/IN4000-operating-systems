
#ifndef TESTING
#define TESTING
#endif
#include <limits.h>

#include "gtest/gtest.h"
#include "fixtures.cpp"

//#include "../2_pre/lock.h"
#include "../2_pre/scheduler.h"
#include "../2_pre/kernel.h"
namespace {


TEST(LockInitTest, SetsProperState) {
    lock_t lock = {LOCKED, 2, (pcb_t*)0x01};

    lock_init(&lock);

    EXPECT_EQ(UNLOCKED, lock.state);
    EXPECT_EQ(-1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);
}

TEST_F(ReadyThreadFixture, UnlocksLock) {
    lock_t lock;

    lock_init(&lock);

    current_running = &thread1;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    lock_release(&lock);

    EXPECT_EQ(UNLOCKED, lock.state);
    EXPECT_EQ(-1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);
}

TEST_F(ReadyThreadFixture, GivesLockToNextInQueue) {
    lock_t lock;

    lock_init(&lock);

    current_running = &thread1;
    current_running->next = &thread2;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    // make thread 2 run
    yield();

    // thread 2 tries to acquire busy lock
    lock_acquire(&lock);

    // double check that thread 2 became blocked
    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ(&thread2, lock.blocked_queue);

    // thread 1 releases lock
    lock_release(&lock);

    // check that thread 2 is holding the lock
    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(2, lock.holder_id);
    EXPECT_EQ(0, lock.blocked_queue);

    // but thread 1 is still running
    EXPECT_EQ(1, current_running->pid);
}

TEST_F(ReadyThreadFixture, OnlyRemovesFirstFromBlockedQueue) {
    lock_t lock;

    lock_init(&lock);

    current_running = &thread1;
    current_running->next = &thread2;
    current_running->next->next = &thread3;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    // make thread 2 run
    yield();

    // thread 2 tries to acquire busy lock -> thread 3 runs
    lock_acquire(&lock);

    // double check that thread 2 became blocked
    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ(&thread2, lock.blocked_queue);

    // thread 3 tries to acquire busy lock -> thread 1 runs
    lock_acquire(&lock);

    // check that thread 1 is holding the lock
    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ(&thread3, lock.blocked_queue->next);

    lock_release(&lock);

    // check that thread 2 is holding the lock
    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(2, lock.holder_id);
    EXPECT_EQ(&thread3, lock.blocked_queue);
    EXPECT_EQ(0, lock.blocked_queue->next);

    // check that thread 2 is ready
    EXPECT_EQ(&thread2, current_running->next);


    // but thread 1 is still running
    EXPECT_EQ(1, current_running->pid);
}

TEST_F(ReadyThreadFixture, AquiresFreeLock) {
    lock_t lock;

    lock_init(&lock);

    EXPECT_EQ(UNLOCKED, lock.state);
    EXPECT_EQ(-1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    current_running = &thread1;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);
}

TEST_F(ReadyThreadFixture, GetsBlockedOnBusyLock) {
    lock_t lock;

    lock_init(&lock);

    EXPECT_EQ(UNLOCKED, lock.state);
    EXPECT_EQ(-1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    current_running = &thread1;

    current_running->next = &thread2;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);

    current_running->next = 0;
    current_running = &thread2;
    current_running->next = &thread1;

    lock_acquire(&lock);

    EXPECT_EQ(LOCKED, lock.state);
    EXPECT_EQ(1, lock.holder_id);
    EXPECT_EQ(&thread2, lock.blocked_queue);
    // check that there is no other ready thread, since the other thread is blocked
    EXPECT_EQ(0, current_running->next);
    //
    // // check that currently running is thread 1
    EXPECT_EQ(1, current_running->pid);
}

}  // namespace
