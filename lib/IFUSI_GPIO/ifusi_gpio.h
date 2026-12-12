#ifndef __IFUSI_GPIO_H
#define __IFUSI_GPIO_H




void configure_gpio_pins(void);
void toggleDebugLed(void);
void setTriggerPinHigh(void);
void setTriggerPinLow(void);
void setPhaseLedHigh(void);
void setPhaseLedLow(void);
int getWirelessRoleSelectPinLevel(void);
#endif