#pragma once
#include <stdint.h>
#include <stdbool.h>

// Keep the signal numbers synchronized with src/ffi.rs.
enum {PAD_WAKE=0, PAD_INIT, PAD_STEER, PAD_JOINED, PAD_FAILED, PAD_LEFT, PAD_LOST, PAD_MISS, PAD_STEER_FAILED};
void pad_run(void) __attribute__((noreturn));
uint64_t pad_ms(void);
uint32_t pad_wait(bool arm, uint32_t timeout);
uint16_t pad_read(void);
uint32_t pad_adc_mv(void);
bool pad_commission(bool steer);
bool pad_rejoin(void);
void pad_send(uint8_t endpoint,bool on);
bool pad_report(uint8_t mask,uint8_t volts,uint8_t pct,uint32_t alarm);
