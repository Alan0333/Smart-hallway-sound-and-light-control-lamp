#ifndef LAMP_H
#define LAMP_H

void lamp_init(void);
void lamp_on(void);
void lamp_off(void);
void lamp_set_duty(uint8_t duty);
uint8_t lamp_get_duty(void);
void lamp_tick_1ms(void);

#endif
