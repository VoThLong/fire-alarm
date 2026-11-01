#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <smtc_modem_api.h>
#include <smtc_modem_utilities.h>
#include <smtc_modem_hal_ext.h>

#if __has_include("../local/lorawan_credentials.h")
#include "../local/lorawan_credentials.h"
#define HAS_LOCAL_CREDENTIALS 1
static const uint8_t dev_eui[] = LORAWAN_DEV_EUI;
static const uint8_t join_eui[] = LORAWAN_JOIN_EUI;
static const uint8_t app_key[] = LORAWAN_APP_KEY;
BUILD_ASSERT(sizeof(dev_eui) == SMTC_MODEM_EUI_LENGTH);
BUILD_ASSERT(sizeof(join_eui) == SMTC_MODEM_EUI_LENGTH);
BUILD_ASSERT(sizeof(app_key) == SMTC_MODEM_KEY_LENGTH);
#else
#define HAS_LOCAL_CREDENTIALS 0
#endif

int random_port_init(const struct device *radio);
int storage_port_init(void);
static bool uplink_queued;
K_SEM_DEFINE(lbm_wake, 0, 1);

void __wrap_smtc_modem_hal_user_lbm_irq(void)
{
	k_sem_give(&lbm_wake);
}

static void check_modem(smtc_modem_return_code_t rc, const char *operation)
{
	if (rc != SMTC_MODEM_RC_OK) {
		printk("LBM %s failed: %d\n", operation, rc);
		k_panic();
	}
}

static void request_test_uplink(void)
{
	static const uint8_t payload[] = {'t', 'e', 's', 't'};

	if (uplink_queued) {
		return;
	}
	check_modem(smtc_modem_set_class(0, SMTC_MODEM_CLASS_A), "Class A");
	check_modem(smtc_modem_request_uplink(0, 2, false, payload,
					      sizeof(payload)), "uplink");
	uplink_queued = true;
}

static void modem_event_callback(void)
{
	smtc_modem_event_t event;
	uint8_t pending;

	while (smtc_modem_get_event(&event, &pending) == SMTC_MODEM_RC_OK) {
		switch (event.event_type) {
		case SMTC_MODEM_EVENT_RESET:
			printk("LBM reset\n");
#if HAS_LOCAL_CREDENTIALS
			smtc_modem_status_mask_t status;

			check_modem(smtc_modem_get_status(0, &status), "status");
			if (status & SMTC_MODEM_STATUS_JOINED) {
				printk("LBM session restored\n");
				request_test_uplink();
				break;
			}
			check_modem(smtc_modem_set_deveui(0, dev_eui), "DevEUI");
			check_modem(smtc_modem_set_joineui(0, join_eui), "JoinEUI");
			/* LoRaWAN 1.0.x uses the same root key in both fields. */
			check_modem(smtc_modem_set_appkey(0, app_key), "AppKey");
			check_modem(smtc_modem_set_nwkkey(0, app_key), "NwkKey");
			check_modem(smtc_modem_set_region(0, SMTC_MODEM_REGION_AS_923_GRP2),
				    "AS923-2 region");
			check_modem(smtc_modem_join_network(0), "OTAA join request");
#else
			printk("No RAK11720 credentials; OTAA disabled\n");
#endif
			break;
		case SMTC_MODEM_EVENT_JOINED:
			printk("LBM joined\n");
			request_test_uplink();
			break;
		case SMTC_MODEM_EVENT_JOINFAIL:
			printk("LBM join failed\n");
			break;
		case SMTC_MODEM_EVENT_TXDONE:
			printk("LBM uplink finished\n");
			break;
		default:
			printk("LBM event: %d\n", event.event_type);
			break;
		}
	}
}

int main(void)
{
	const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));

	if (!device_is_ready(radio)) {
		printk("RAK11720 SX1262 radio is not ready\n");
		return 0;
	}
	int rc = storage_port_init();

	if (rc != 0) {
		printk("LBM NVS init failed: %d\n", rc);
		return 0;
	}
	rc = random_port_init(radio);
	if (rc != 0) {
		printk("LBM SX1262 entropy init failed: %d\n", rc);
		return 0;
	}

	smtc_modem_hal_init(radio);
	/* LBM instantiates modem_radio with a NULL radio context for SX126X and
	 * the Zephyr glue never registers it. Without this call the first radio
	 * access jumps through a NULL pointer (Usage Fault, PC=0).
	 */
	smtc_modem_set_radio_context(radio);
#if !HAS_LOCAL_CREDENTIALS
	printk("No RAK11720 credentials; modem not started\n");
	return 0;
#endif
	smtc_modem_init(modem_event_callback);
	printk("RAK11720 LBM modem initialized\n");

	while (true) {
		uint32_t delay_ms = smtc_modem_run_engine();

		if (!smtc_modem_is_irq_flag_pending()) {
			(void)k_sem_take(&lbm_wake, K_MSEC(MIN(delay_ms, 1000U)));
		}
	}
}
