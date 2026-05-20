#ifndef __ENCODER_H__
#define __ENCODER_H__

void Encoder_Init(void);
void Encoder_Tick(void);
void Encoder_UpdateSpeed(void);
int16_t Encoder_GetSpeedL(void);
int16_t Encoder_GetSpeedR(void);
void Encoder_Clear(void);

#endif
