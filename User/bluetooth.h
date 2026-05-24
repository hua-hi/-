#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#include "debug.h"

#define BT_CMD_FORWARD  'F'
#define BT_CMD_BACKWARD 'B'
#define BT_CMD_LEFT     'L'
#define BT_CMD_RIGHT    'R'
#define BT_CMD_STOP     'S'
#define BT_CMD_CALIB    'C'  /* 把当前姿态设为平衡零点 */

extern volatile uint8_t  bt_cmd;
extern volatile uint16_t bt_timeout_cnt;  /* 每10ms+1，超50自动置STOP */

void BT_Init(void);
void BT_SendAngle(float angle);
void BT_SendEncoder(int16_t left, int16_t right);

#endif
