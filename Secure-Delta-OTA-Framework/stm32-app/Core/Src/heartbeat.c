/**
 * @file heartbeat.c
 * @brief  Standalone heartbeat module for STM32 -> ESP32 UART telemetry.
 *
 * Computes and periodically sends a binary heartbeat packet containing:
 *   - CPU load (%)
 *   - Memory used / free (KB)
 *   - UART traffic in/out (bytes since last heartbeat)
 */

#include "heartbeat.h"
#include "stm32f4xx_hal.h"

/* Linker symbols for RAM usage calculations */
extern uint32_t _sdata[];
extern uint32_t _ebss[];
extern uint32_t _estack[];

/* DWT cycle counter helpers */
#define DWT_CYCCNT_ENABLE() do { \
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; \
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; \
} while(0)

#define DWT_CYCCNT() (DWT->CYCCNT)

typedef enum {
    HB_STATE_IDLE = 0,
    HB_STATE_ACTIVE
} HB_State_t;

typedef struct {
    UART_HandleTypeDef *huart;
    uint32_t period_ms;
    uint32_t last_send_ms;

    HB_State_t state;
    uint32_t last_mark;
    uint32_t active_cycles;
    uint32_t idle_cycles;

    uint32_t traffic_in;
    uint32_t traffic_out;
} Heartbeat_t;

static Heartbeat_t hb = {0};

void Heartbeat_Init(UART_HandleTypeDef *huart, uint32_t period_ms) {
    hb.huart = huart;
    hb.period_ms = period_ms ? period_ms : HEARTBEAT_DEFAULT_MS;
    hb.last_send_ms = 0;
    hb.state = HB_STATE_IDLE;
    hb.last_mark = 0;
    hb.active_cycles = 0;
    hb.idle_cycles = 0;
    hb.traffic_in = 0;
    hb.traffic_out = 0;

    DWT_CYCCNT_ENABLE();
    hb.last_mark = DWT_CYCCNT();
}

static void hb_mark(HB_State_t new_state) {
    uint32_t now = DWT_CYCCNT();
    if (hb.state == HB_STATE_IDLE && new_state == HB_STATE_ACTIVE) {
        hb.idle_cycles += (now - hb.last_mark);
    } else if (hb.state == HB_STATE_ACTIVE && new_state == HB_STATE_IDLE) {
        hb.active_cycles += (now - hb.last_mark);
    }
    hb.state = new_state;
    hb.last_mark = now;
}

void Heartbeat_MarkActive(void) {
    hb_mark(HB_STATE_ACTIVE);
}

void Heartbeat_MarkIdle(void) {
    hb_mark(HB_STATE_IDLE);
}

void Heartbeat_RecordRx(uint32_t bytes) {
    hb.traffic_in += bytes;
}

void Heartbeat_RecordTx(uint32_t bytes) {
    hb.traffic_out += bytes;
}

static void hb_compute_and_send(void) {
    uint32_t now = DWT_CYCCNT();
    if (hb.state == HB_STATE_ACTIVE) {
        hb.active_cycles += (now - hb.last_mark);
    } else {
        hb.idle_cycles += (now - hb.last_mark);
    }
    hb.last_mark = now;

    uint32_t total_cycles = hb.active_cycles + hb.idle_cycles;
    uint8_t cpu_load = 0;
    if (total_cycles > 0) {
        cpu_load = (uint8_t)((hb.active_cycles * 100U) / total_cycles);
    }

    /* Memory usage: static RAM + stack used */
    uint32_t ram_start = (uint32_t)&_sdata[0];
    uint32_t ram_end = (uint32_t)&_estack[0];
    uint32_t heap_start = (uint32_t)&_ebss[0];
    uint32_t msp = __get_MSP();
    uint32_t total_ram = ram_end - ram_start;
    uint32_t mem_used = (heap_start - ram_start) + (ram_end - msp);
    uint32_t mem_free = total_ram - mem_used;

    /* Convert to KB (rounded) to keep packet compact */
    uint16_t mem_used_kb = (uint16_t)((mem_used + 512U) / 1024U);
    uint16_t mem_free_kb = (uint16_t)((mem_free + 512U) / 1024U);

    uint32_t traffic_in = hb.traffic_in;
    uint32_t traffic_out = hb.traffic_out;

    /* Build fixed-length binary packet */
    uint8_t packet[HEARTBEAT_PACKET_LEN];
    uint8_t idx = 0;
    packet[idx++] = HEARTBEAT_SYNC;
    packet[idx++] = HEARTBEAT_PAYLOAD_LEN;
    packet[idx++] = cpu_load;
    packet[idx++] = (uint8_t)(mem_used_kb & 0xFF);
    packet[idx++] = (uint8_t)((mem_used_kb >> 8) & 0xFF);
    packet[idx++] = (uint8_t)(mem_free_kb & 0xFF);
    packet[idx++] = (uint8_t)((mem_free_kb >> 8) & 0xFF);
    packet[idx++] = (uint8_t)(traffic_in & 0xFF);
    packet[idx++] = (uint8_t)((traffic_in >> 8) & 0xFF);
    packet[idx++] = (uint8_t)((traffic_in >> 16) & 0xFF);
    packet[idx++] = (uint8_t)((traffic_in >> 24) & 0xFF);
    packet[idx++] = (uint8_t)(traffic_out & 0xFF);
    packet[idx++] = (uint8_t)((traffic_out >> 8) & 0xFF);
    packet[idx++] = (uint8_t)((traffic_out >> 16) & 0xFF);
    packet[idx++] = (uint8_t)((traffic_out >> 24) & 0xFF);

    uint8_t checksum = 0;
    for (uint8_t i = 0; i < idx; i++) {
        checksum ^= packet[i];
    }
    packet[idx++] = checksum;

    /* Best-effort transmit; do not block forever */
    if (hb.huart != NULL) {
        HAL_UART_Transmit(hb.huart, packet, sizeof(packet), 100);
    }

    /* Reset accumulators for next period */
    hb.active_cycles = 0;
    hb.idle_cycles = 0;
    hb.traffic_in = 0;
    hb.traffic_out = 0;
}

void Heartbeat_Tick(void) {
    if (hb.huart == NULL) {
        return;
    }

    uint32_t now = HAL_GetTick();
    if ((now - hb.last_send_ms) >= hb.period_ms) {
        hb.last_send_ms = now;
        hb_compute_and_send();
    }
}
