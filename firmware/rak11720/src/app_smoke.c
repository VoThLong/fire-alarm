#include <errno.h>

#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "app_alarm.h"
#include "app_lorawan.h"
#include "app_smoke.h"

#define SMOKE_THREAD_STACK_SZ 2048
#define SMOKE_THREAD_PRIORITY 3

/* Detection tuning — PLACEHOLDER defaults until calibrated against real
 * smoke on hardware (burn an incense stick near the sensor, read the
 * "smoke:" log line and adjust). All thresholds are relative to the
 * baseline so they survive unit-to-unit LED and ADC variation.
 */
#define SMOKE_POLL_MS        40
#define SMOKE_LOG_DIV        25	/* ~1 s at the 25 Hz effective rate */
#define SMOKE_BASELINE_DIV   256	/* EMA alpha ~1/256, tau ~10 s */
#define SMOKE_RISE_NUM       5	/* alarm level = baseline + baseline/5 (+20%) */
#define SMOKE_DELTA_MIN      80	/* floor for near-zero clean-air counts */
#define SMOKE_CLEAR_DIV      10	/* clear level = baseline + baseline/10 (+10%) */
#define SMOKE_SUSTAIN_MS     1200	/* level must hold this long (1.2 s) */
#define SMOKE_CLEAR_MS       5000	/* and quiet must hold this long (5 s) */
#define SMOKE_FAST_MULT      4	/* instant trip at baseline*4 + FAST_ABS */
#define SMOKE_FAST_ABS       20000UL

/* FPort 2 payload v0 — provisional until the payload schema is agreed
 * with the web team: 0x01 alarm started, 0x02 alarm cleared.
 */
#define PAYLOAD_ALARM  0x01
#define PAYLOAD_CLEAR  0x02

/* Slot 1 gave the strongest clean-air counts in the HydraBus probe
 * (~1150 vs ~720/30), so it is the primary smoke channel (the driver
 * exposes it as SENSOR_CHAN_RED per its LED1-PA register). Slot 2 is
 * logged alongside; swap the primary if hardware calibration shows the
 * other channel reacts harder to smoke.
 */
static const enum sensor_channel smoke_channels[] = {
	SENSOR_CHAN_RED, SENSOR_CHAN_IR,
};

K_THREAD_STACK_DEFINE(smoke_stack, SMOKE_THREAD_STACK_SZ);
static struct k_thread smoke_thread_data;

static bool alarm_state;
static long baseline;
static uint32_t over_ms;
static uint32_t under_ms;

static void alarm_event(bool active)
{
	uint8_t payload[1] = { active ? PAYLOAD_ALARM : PAYLOAD_CLEAR };

	/* Local alarm first, network second: the buzzer must not depend on
	 * the modem being alive (ARCHITECTURE.md invariant).
	 */
	app_alarm_set(active);
	int rc = app_lorawan_send_uplink(2, payload, sizeof(payload), true);

	printk("smoke: alarm %s, uplink queued rc=%d\n",
	       active ? "ON" : "OFF", rc);
}

static int read_channels(const struct device *dev, uint32_t out[])
{
	struct sensor_value v;

	if (sensor_sample_fetch(dev) != 0) {
		return -EIO;
	}
	for (size_t i = 0; i < ARRAY_SIZE(smoke_channels); i++) {
		if (sensor_channel_get(dev, smoke_channels[i], &v) != 0) {
			return -EIO;
		}
		out[i] = v.val1;
	}
	return 0;
}

static void smoke_thread_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(max30105));
	uint32_t ch[ARRAY_SIZE(smoke_channels)];
	uint32_t log_tick = 0;

	printk("Smoke thread started\n");

	while (true) {
		k_msleep(SMOKE_POLL_MS);

		if (read_channels(dev, ch) != 0) {
			continue;
		}
		uint32_t primary = ch[0];

		if (baseline == 0 && !alarm_state) {
			baseline = primary;
			continue;
		}

		/* Baseline tracks clean air only; frozen while alarming so a
		 * long fire cannot let the alarm "drift off".
		 */
		if (!alarm_state) {
			baseline += ((long)primary - baseline) / SMOKE_BASELINE_DIV;
		}

		long rise = (long)(SMOKE_DELTA_MIN + baseline / SMOKE_RISE_NUM);
		bool fast = baseline > 0 &&
			    primary > baseline * SMOKE_FAST_MULT + SMOKE_FAST_ABS;

		if (!alarm_state) {
			if (primary > baseline + rise || fast) {
				over_ms += SMOKE_POLL_MS;
				if (over_ms >= SMOKE_SUSTAIN_MS) {
					alarm_state = true;
					over_ms = 0;
					under_ms = 0;
					alarm_event(true);
				}
			} else {
				if (over_ms >= SMOKE_POLL_MS) {
					over_ms -= SMOKE_POLL_MS;
				} else {
					over_ms = 0;
				}
			}
		} else {
			if (primary <= baseline + baseline / SMOKE_CLEAR_DIV) {
				under_ms += SMOKE_POLL_MS;
				if (under_ms >= SMOKE_CLEAR_MS) {
					alarm_state = false;
					over_ms = 0;
					under_ms = 0;
					alarm_event(false);
					baseline = primary;
				}
			} else {
				if (under_ms >= SMOKE_POLL_MS) {
					under_ms -= SMOKE_POLL_MS;
				} else {
					under_ms = 0;
				}
			}
		}

		if (++log_tick >= SMOKE_LOG_DIV) {
			log_tick = 0;
			printk("smoke: ch=%u %u/%u base=%ld %s\n", primary,
			       ch[0], ch[1], baseline,
			       alarm_state ? "ALARM" : "idle");
		}
	}
}

int app_smoke_init(void)
{
	const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(max30105));

	if (!device_is_ready(dev)) {
		printk("MAX30105 not ready\n");
		return -ENODEV;
	}

	k_thread_create(&smoke_thread_data, smoke_stack,
			K_THREAD_STACK_SIZEOF(smoke_stack),
			smoke_thread_entry, NULL, NULL, NULL,
			SMOKE_THREAD_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&smoke_thread_data, "smoke_detect");

	return 0;
}
