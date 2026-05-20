#ifndef __SENSOR_H__
#define __SENSOR_H__

void    Sensor_Init(void);
int16_t Sensor_Read(void);
uint8_t Sensor_GetRaw(void);

#endif
