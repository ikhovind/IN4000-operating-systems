#include "gtest/gtest.h"

#ifndef TESTING
#define TESTING
#endif
#include "../2_pre/lock.h"
#include "../2_pre/kernel.h"

class ReadyThreadFixture : public ::testing::Test {
protected:
    pcb_t thread1;
    pcb_t thread2;
    pcb_t thread3;

    void SetUp() override {
        // Initialize the common struct
        thread1 = (pcb_t){
            .next = 0,
            .previous = 0,
            .stack_pointer = 0x1A004,
            .base_pointer = 0x1A000,
            .k_stack_pointer = 0,
            .k_base_pointer = 0,
            .status = STATUS_READY,
            .type = THREAD,
            .instruction_pointer = (void*)0x100,
            .pid = 1,
        };

        thread2 = {
            .next = 0,
            .previous = 0,
            .stack_pointer = 0x1C004,
            .base_pointer = 0x1C000,
            .k_stack_pointer = 0,
            .k_base_pointer = 0,
            .status = STATUS_READY,
            .type = THREAD,
            .instruction_pointer = (void*)0x200,
            .pid = 2,
    };

    thread3 = {
        .next = 0,
        .previous = 0,
        .stack_pointer = 0x1E004,
        .base_pointer = 0x1E000,
        .k_stack_pointer = 0,
        .k_base_pointer = 0,
        .status = STATUS_FIRST_TIME,
        .type = THREAD,
        .instruction_pointer = (void*)0x300,
        .pid = 3,
    };

};
};
