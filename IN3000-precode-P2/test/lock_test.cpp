
#ifndef TESTING
#define TESTING
#endif
#include <limits.h>

#include "gtest/gtest.h"

#include "../2_pre/lock.h"
// #include "../2_pre/scheduler.h"
#include "../2_pre/kernel.h"
namespace {

class LockTest : public ::testing::Test {
protected:
    pcb_t thread1;
    pcb_t thread2;

    void SetUp() override {
        // Initialize the common struct
        thread1 = {
            .next = 0,
            .previous = 0,
            .stack_pointer = 0x1A004,
            .base_pointer = 0x1A000,
            .k_stack_pointer = 0,
            .k_base_pointer = 0,
            .status = STATUS_FIRST_TIME,
            .type = THREAD,
            .program_counter = 0x100,
            .pid = 1,
        };

        thread2 = {
            .next = 0,
            .previous = 0,
            .stack_pointer = 0x1C004,
            .base_pointer = 0x1C000,
            .k_stack_pointer = 0,
            .k_base_pointer = 0,
            .status = STATUS_FIRST_TIME,
            .type = THREAD,
            .program_counter = 0x200,
            .pid = 2,
    };
};
};



// Tests negative input.
TEST(LockInitTest, SetsProperState) {
    lock_t lock = {LOCKED, 2, (pcb_t*)0x01};

    lock_init(&lock);

    EXPECT_EQ(UNLOCKED, lock.state);
    EXPECT_EQ(-1, lock.holder_id);
    EXPECT_EQ((pcb_t*)0x00, lock.blocked_queue);
}

//Tests negative input.
TEST_F(LockTest, AquiresFreeLock) {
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

TEST_F(LockTest, GetsBlockedOnBusyLock) {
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
    //
    // // check that currently running is thread 1
    EXPECT_EQ(1, current_running->pid);
}

}  // namespace
