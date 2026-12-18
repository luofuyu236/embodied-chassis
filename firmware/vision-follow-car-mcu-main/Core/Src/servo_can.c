#include "servo_can.h"
#include <string.h>
#include <stdbool.h>

/*
 * DlaSteer-100K 转向执行器：0x230 指令 / 0x231 状态。
 *
 * 0x230 控制板发 20 ms
 *   [0:1] i16 目标 ‰ -1000..1000
 *   [2]   标志 b0 使能 b1 单位=mm b2 回中 b3 清故障(上升沿)
 *   [3]   速度限制 0..255 (0=对端默认)
 *   [4]   序列号(每帧自增)
 *   [5]   指令超时 x10 ms (0=对端默认)
 *   [6][7] 保留 0
 *
 * 0x231 执行器发 20 ms
 *   [0:1] i16 位置 ‰   [2:3] i16 位置 mm x10
 *   [4]   状态位        [5] 故障码   [6] i8 Iq A x10   [7] 序列号回显
 */

#define STEER_CMD_ID   0x230U
#define STEER_STAT_ID  0x231U

static int16_t  s_target_permille;
static uint8_t  s_enable;
static uint8_t  s_speed_limit;
static uint8_t  s_seq;
static uint8_t  s_clear_fault;

static HAL_StatusTypeDef send_cmd(ServoCAN_t *s)
{
  CAN_TxHeaderTypeDef txHeader;
  uint8_t txData[8];
  uint32_t TxMailbox;

  if (s == NULL) {
    return HAL_ERROR;
  }

  txHeader.StdId = STEER_CMD_ID;
  txHeader.ExtId = 0;
  txHeader.RTR = CAN_RTR_DATA;
  txHeader.IDE = CAN_ID_STD;
  txHeader.DLC = 8;
  txHeader.TransmitGlobalTime = DISABLE;

  txData[0] = (uint8_t)((uint16_t)s_target_permille & 0xFFU);
  txData[1] = (uint8_t)(((uint16_t)s_target_permille >> 8) & 0xFFU);
  txData[2] = 0U;
  if ((s_enable != 0U) && (s->actuation_allowed != 0U)) {
    txData[2] |= 0x01U;
  }
  if (s_clear_fault != 0U) {
    txData[2] |= 0x08U;
    s_clear_fault = 0U;
  }
  txData[3] = s_speed_limit;
  txData[4] = s_seq++;
  txData[5] = 0U;
  txData[6] = 0U;
  txData[7] = 0U;

  return HAL_CAN_AddTxMessage(&hcan1, &txHeader, txData, &TxMailbox);
}

void ServoCAN_Init(ServoCAN_t *s, uint8_t node_id)
{
  (void)node_id;
  if (s == NULL) {
    return;
  }
  s->node_id = 1U;
  s->can_id = STEER_CMD_ID;
  s->heartbeat_seen = false;
  s->status = 0U;
  s->abs_pos = 0;
  s->alarm_code_low = 0U;
  s->alarm_code_high = 0U;
  s->actuation_allowed = 0U;
  s->refused_count = 0U;

  s_target_permille = 0;
  s_enable = 0U;
  s_speed_limit = 0U;
  s_seq = 0U;
  s_clear_fault = 0U;
}

void ServoCAN_OnRxFrame(ServoCAN_t *s, uint32_t std_id, const uint8_t data[8])
{
  int16_t pos;

  if ((s == NULL) || (std_id != STEER_STAT_ID) || (data == NULL)) {
    return;
  }

  pos = (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
  s->abs_pos = pos;
  s->status = data[4];
  s->alarm_code_low = data[5];
  s->alarm_code_high = 0U;
  s->heartbeat_seen = true;
}

void ServoCAN_SetActuationAllowed(ServoCAN_t *s, uint8_t allowed)
{
  if (s != NULL) {
    s->actuation_allowed = (allowed != 0U) ? 1U : 0U;
  }
}

HAL_StatusTypeDef ServoCAN_SendLink(ServoCAN_t *s)
{
  return send_cmd(s);
}

HAL_StatusTypeDef ServoCAN_Enable(ServoCAN_t *s, uint8_t enable)
{
  if (s == NULL) {
    return HAL_ERROR;
  }
  if ((enable != 0U) && (s->actuation_allowed == 0U)) {
    s->refused_count++;
    return HAL_ERROR;
  }
  s_enable = (enable != 0U) ? 1U : 0U;
  return send_cmd(s);
}

HAL_StatusTypeDef ServoCAN_SetMaxSpeedForPositioning(ServoCAN_t *s, int32_t speed)
{
  (void)s;
  if (speed < 0) {
    speed = 0;
  }
  if (speed > 255) {
    speed = 255;
  }
  s_speed_limit = (uint8_t)speed;
  return HAL_OK;
}

HAL_StatusTypeDef ServoCAN_GoToAbsolutePosition(ServoCAN_t *s, int32_t position)
{
  if (s == NULL) {
    return HAL_ERROR;
  }
  if (s->actuation_allowed == 0U) {
    s->refused_count++;
    return HAL_ERROR;
  }
  if (position > 1000) {
    position = 1000;
  }
  if (position < -1000) {
    position = -1000;
  }
  s_target_permille = (int16_t)position;
  return HAL_OK;
}

HAL_StatusTypeDef ServoCAN_MoveRelative(ServoCAN_t *s, int32_t offset)
{
  (void)s;
  (void)offset;
  return HAL_OK;
}

HAL_StatusTypeDef ServoCAN_SetSpeedMode(ServoCAN_t *s, int32_t speed)
{
  (void)s;
  (void)speed;
  return HAL_OK;
}

HAL_StatusTypeDef ServoCAN_StopHoldEnable(ServoCAN_t *s)
{
  if (s == NULL) {
    return HAL_ERROR;
  }
  s_enable = 0U;
  return send_cmd(s);
}

HAL_StatusTypeDef ServoCAN_StopAndDisable(ServoCAN_t *s)
{
  if (s == NULL) {
    return HAL_ERROR;
  }
  s_enable = 0U;
  return send_cmd(s);
}

HAL_StatusTypeDef ServoCAN_ClearAlarm(ServoCAN_t *s)
{
  if (s == NULL) {
    return HAL_ERROR;
  }
  s_clear_fault = 1U;
  return send_cmd(s);
}

HAL_StatusTypeDef ServoCAN_WriteCurrentPositionAsZero(ServoCAN_t *s, int32_t new_pos)
{
  (void)s;
  (void)new_pos;
  return HAL_OK;
}

/* 主循环里那个实例的拒绝计数，给诊断用(ST? / 参数表)。
 * 挡下要看得见 —— 一个静默的拒绝，和一条坏掉的链路，从外面看是一样的。 */
extern ServoCAN_t g_servo;
uint32_t g_servo_refused_count(void)
{
  return g_servo.refused_count;
}
