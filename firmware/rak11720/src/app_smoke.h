#ifndef APP_SMOKE_H_
#define APP_SMOKE_H_

/**
 * @brief Initialize the MAX30105 smoke sensor and start the detection thread.
 *
 * @return 0 on success, negative errno code if the sensor is absent or its
 * init sequence fails. The device keeps running LoRaWAN either way; the
 * caller decides what to do with the return value.
 */
int app_smoke_init(void);

#endif /* APP_SMOKE_H_ */
