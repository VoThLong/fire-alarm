#ifndef APP_LORAWAN_H_
#define APP_LORAWAN_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize LoRaWAN modem, radio, storage, and start the modem worker thread.
 *
 * @return 0 on success, negative errno code on failure.
 */
int app_lorawan_init(void);

/**
 * @brief Check if the node is currently joined to the network.
 *
 * @return true if joined, false otherwise.
 */
bool app_lorawan_is_joined(void);

/**
 * @brief Enqueue an uplink payload to be sent by the LoRaWAN worker thread.
 *
 * Thread-safe: pushes data to an internal message queue and signals the modem thread.
 *
 * @param port Application port (FPort, e.g. 2).
 * @param data Pointer to payload buffer.
 * @param len Length of payload in bytes (up to 64 bytes).
 * @param confirmed true for confirmed uplink, false for unconfirmed.
 * @return 0 on success, negative errno code on failure (e.g. -ENOMEM if queue full, -EINVAL).
 */
int app_lorawan_send_uplink(uint8_t port, const uint8_t *data, uint8_t len, bool confirmed);

#endif /* APP_LORAWAN_H_ */
