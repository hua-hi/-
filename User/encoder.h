#ifndef __ENCODER_H
#define __ENCODER_H

#include "debug.h"

void    Encoder_Init(void);
int16_t Encoder_GetLeft(void);   /* ticks/周期，正转为正 */
int16_t Encoder_GetRight(void);  /* ticks/周期，正转为正 */

#endif
