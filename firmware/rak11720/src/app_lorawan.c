#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <smtc_modem_api.h>
#include <smtc_modem_utilities.h>
#include <smtc_modem_hal_ext.h>

#include "app_lorawan.h"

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

#define LORAWAN_MAX_PAYLOAD_SIZE 64
#define LORAWAN_MSGQ_DEPTH       4
#define LORAWAN_THREAD_STACK_SZ  2048
#define LORAWAN_THREAD_PRIORITY  2

struct lorawan_uplink_msg {
	uint8_t port;
	uint8_t len;
	bool confirmed;
	uint8_t payload[LORAWAN_MAX_PAYLOAD_SIZE];
};

K_MSGQ_DEFINE(lorawan_msgq, sizeof(struct lorawan_uplink_msg), LORAWAN_MSGQ_DEPTH, 4);
K_SEM_DEFINE(lbm_wake, 0, 1);
K_THREAD_STACK_DEFINE(lorawan_thread_stack, LORAWAN_THREAD_STACK_SZ);

static struct k_thread lorawan_thread_data;
static volatile bool is_joined;

int random_port_init(const struct device *radio);
int storage_port_init(void);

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
				is_joined = true;
				break;
			}
			is_joined = false;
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
			is_joined = false;
#endif
			break;
		case SMTC_MODEM_EVENT_JOINED:
			printk("LBM joined network\n");
			is_joined = true;
			break;
		case SMTC_MODEM_EVENT_JOINFAIL:
			printk("LBM join failed\n");
			is_joined = false;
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

static void lorawan_thread_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	printk("LoRaWAN worker thread started (prio %d)\n", LORAWAN_THREAD_PRIORITY);

	while (true) {
		uint32_t delay_ms = smtc_modem_run_engine();

		if (is_joined) {
			struct lorawan_uplink_msg msg;
			if (k_msgq_get(&lorawan_msgq, &msg, K_NO_WAIT) == 0) {
				check_modem(smtc_modem_set_class(0, SMTC_MODEM_CLASS_A), "Class A");
				smtc_modem_return_code_t rc = smtc_modem_request_uplink(
					0, msg.port, msg.confirmed, msg.payload, msg.len);
				if (rc == SMTC_MODEM_RC_OK) {
					printk("LBM uplink queued: port=%u len=%u\n",
					       msg.port, msg.len);
					delay_ms = smtc_modem_run_engine();
				} else {
					printk("LBM request_uplink error: %d\n", rc);
				}
			}
		}

		if (!smtc_modem_is_irq_flag_pending()) {
			(void)k_sem_take(&lbm_wake, K_MSEC(MIN(delay_ms, 1000U)));
		}
	}
}

bool app_lorawan_is_joined(void)
{
	return is_joined;
}

int app_lorawan_send_uplink(uint8_t port, const uint8_t *data, uint8_t len, bool confirmed)
{
	if (data == NULL && len > 0) {
		return -EINVAL;
	}
	if (len > LORAWAN_MAX_PAYLOAD_SIZE) {
		return -EMSGSIZE;
	}

	struct lorawan_uplink_msg msg = {
		.port = port,
		.len = len,
		.confirmed = confirmed,
	};
	if (len > 0) {
		memcpy(msg.payload, data, len);
	}

	int ret = k_msgq_put(&lorawan_msgq, &msg, K_NO_WAIT);
	if (ret == 0) {
		k_sem_give(&lbm_wake);
	}
	return ret;
}

int app_lorawan_init(void)
{
	const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));

	if (!device_is_ready(radio)) {
		printk("RAK11720 SX1262 radio is not ready\n");
		return -ENODEV;
	}

	int rc = storage_port_init();
	if (rc != 0) {
		printk("LBM NVS init failed: %d\n", rc);
		return rc;
	}

	rc = random_port_init(radio);
	if (rc != 0) {
		printk("LBM SX1262 entropy init failed: %d\n", rc);
		return rc;
	}

	smtc_modem_hal_init(radio);
	smtc_modem_set_radio_context(radio);

#if !HAS_LOCAL_CREDENTIALS
	printk("No RAK11720 credentials; modem not started\n");
	return -ENOENT;
#endif

	smtc_modem_init(modem_event_callback);
	printk("RAK11720 LBM modem initialized\n");

	k_thread_create(&lorawan_thread_data, lorawan_thread_stack,
			K_THREAD_STACK_SIZEOF(lorawan_thread_stack),
			lorawan_thread_entry, NULL, NULL, NULL,
			LORAWAN_THREAD_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&lorawan_thread_data, "lorawan_worker");

	return 0;
}
