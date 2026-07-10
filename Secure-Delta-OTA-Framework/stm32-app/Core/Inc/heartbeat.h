/**
 * @file heartbeat.h
 * @brief  Standalone heartbeat module for STM32 -> ESP32 UART telemetry.
 *
 * This module is completely self-contained.  It does not modify OTA state
 * machines; it only consumes function calls from the main loop and UART
 * callbacks to compute CPU load, memory overhead, and traffic in/out.
 */

#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* Heartbeat protocol constants */
#define HEARTBEAT_SYNC          0x10
#define HEARTBEAT_PAYLOAD_LEN   14
#define HEARTBEAT_PACKET_LEN    (1 + 1 + HEARTBEAT_PAYLOAD_LEN + 1)

/* Default heartbeat interval (ms) */
#define HEARTBEAT_DEFAULT_MS    5000

/**
 * @brief  Initialize the heartbeat module.
 * @param  huart      UART handle used to send heartbeat messages to ESP32.
 * @param  period_ms  Period between heartbeat messages.
 */
void Heartbeat_Init(UART_HandleTypeDef *huart, uint32_t period_ms);

/**
 * @brief  Call from the main loop.  Sends a heartbeat packet when the
 *         configured period has elapsed.
 */
void Heartbeat_Tick(void);

/**
 * @brief  Mark the start of active work.  Call before OTA_Process() / Application_Run().
 */
void Heartbeat_MarkActive(void);

/**
 * @brief  Mark the start of idle / wait.  Call before HAL_Delay() or idle loops.
 */
void Heartbeat_MarkIdle(void);

/**
 * @brief  Record bytes received from ESP32.
 */
void Heartbeat_RecordRx(uint32_t bytes);

/**
 * @brief  Record bytes transmitted to ESP32.
 */
void Heartbeat_RecordTx(uint32_t bytes);

#endif /* HEARTBEAT_H */
