#ifndef TOUCH_WAKEUP_H
#define TOUCH_WAKEUP_H

#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32
#define TOUCH_GPIO 32       //TOUCH_PAD_NUM9
#else
#define TOUCH_GPIO 7        //TOUCH_PAD_NUM7: T7 contact of the Franzininho WiFi LAB01
#endif

//configures the touch pad, calibrates it and enables it as a wakeup source
void touch_wakeup_init(void);

//waits until the finger leaves the pad
void touch_wait_release(void);

#endif // TOUCH_WAKEUP_H
