#ifndef TESTING
#define TESTING
#endif
#include <limits.h>

#include "gtest/gtest.h"
#include "fixtures.cpp"

#include "../2_pre/lock.h"
#include "../2_pre/scheduler.h"
#include "../2_pre/kernel.h"
namespace {

TEST_F(ReadyThreadFixture, YieldSchedulesNextThread) {
    /*
     * yield from thread 1 to thread 2
    */
    current_running = &thread1;

    thread1.status = STATUS_READY;

    current_running->next = &thread2;

    thread2.status = STATUS_READY;

    yield();

    EXPECT_EQ(&thread2, current_running);
    EXPECT_EQ(STATUS_READY, thread1.status);
    EXPECT_EQ(STATUS_READY, thread2.status);
    EXPECT_EQ(&thread1, thread2.next);
    EXPECT_EQ(0, thread1.next);
    EXPECT_EQ(&thread2, thread1.previous);
}

TEST_F(ReadyThreadFixture, YieldWorksWithThreeThreads) {
    /*
    * check that it moves from
    *
    * t1 -> t2 -> t3
    *
    * to:
    * t2 -> t3 -> t1
    */
    current_running = &thread1;

    thread1.status = STATUS_READY;

    current_running->next = &thread2;

    thread2.status = STATUS_READY;

    thread2.previous = &thread1;
    thread2.next = &thread3;

    thread3.previous = &thread2;
    thread3.status = STATUS_READY;

    yield();

    // T2 is running
    EXPECT_EQ(&thread2, current_running);
    EXPECT_EQ(STATUS_READY, thread1.status);
    EXPECT_EQ(STATUS_READY, thread2.status);
    EXPECT_EQ(STATUS_READY, thread3.status);

    // t2->t3->t1
    EXPECT_EQ(&thread3, thread2.next);
    EXPECT_EQ(&thread1, thread3.next);
    EXPECT_EQ(0, thread1.next);

    // t2<-t3<-t1
    EXPECT_EQ(0, thread2.previous);
    EXPECT_EQ(&thread2, thread3.previous);
    EXPECT_EQ(&thread3, thread1.previous);
}

TEST_F(ReadyThreadFixture, ExitRemovesThreadFromReadyQueue) {
    /*
     * yield from thread 1 to thread 2
    */
    current_running = &thread1;

    thread1.status = STATUS_READY;

    current_running->next = &thread2;

    thread2.status = STATUS_READY;

    testing_exit();

    EXPECT_EQ(&thread2, current_running);
    EXPECT_EQ(STATUS_READY, thread2.status);
    EXPECT_EQ(0, current_running->next);
    EXPECT_EQ(0, current_running->previous);

    EXPECT_EQ(STATUS_EXITED, thread1.status);
    EXPECT_EQ(0, thread1.next);
    EXPECT_EQ(0, thread1.previous);
}
}
