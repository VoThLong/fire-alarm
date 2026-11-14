#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "app_lorawan.h"
#include "app_smoke.h"

int main(void)
{
	printk("=== RAK11720 Fire Alarm System Starting ===\n");

	int rc = app_lorawan_init();
	if (rc != 0) {
		printk("LoRaWAN init failed (code: %d)\n", rc);
		return 0;
	}

	/* The device stays useful even if the sensor is missing: LoRaWAN
	 * heartbeats keep flowing and the local alarm thread is unaffected.
	 */
	rc = app_smoke_init();
	if (rc != 0) {
		printk("Smoke sensor init failed (code: %d); "
		       "continuing without local detection\n", rc);
	}

	uint32_t heartbeat_seq = 0;

	while (true) {
		if (app_lorawan_is_joined()) {
			uint8_t payload[4];
			payload[0] = (uint8_t)(heartbeat_seq >> 24);
			payload[1] = (uint8_t)(heartbeat_seq >> 16);
			payload[2] = (uint8_t)(heartbeat_seq >> 8);
			payload[3] = (uint8_t)(heartbeat_seq & 0xFF);

			printk("Main thread: queuing heartbeat #%u to port 2...\n", heartbeat_seq);
			int send_rc = app_lorawan_send_uplink(2, payload, sizeof(payload), false);
			if (send_rc == 0) {
				heartbeat_seq++;
			} else {
				printk("Main thread: failed to queue uplink: %d\n", send_rc);
			}
		} else {
			printk("Main thread: waiting for LoRaWAN join...\n");
		}

		k_sleep(K_SECONDS(30));
	}

	return 0;
}
