#ifndef APP_ALARM_H_
#define APP_ALARM_H_

#include <stdbool.h>

/**
 * @brief Turn the local fire alarm (buzzer + LED) on or off.
 *
 * Thread-safe; callable from any context. The rendering (EN 54-3 temporal
 * pattern on the buzzer, steady LED) runs in a dedicated thread and never
 * consults the LoRaWAN network state.
 *
 * @param on true to start alarming, false to stop.
 */
void app_alarm_set(bool on);

#endif /* APP_ALARM_H_ */
