#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/printk.h>

#include "app_alarm.h"

/* Buzzer module triggers on LOW (GPIO_ACTIVE_LOW in the overlay), LED is
 * active high. Configured inactive immediately so a floating pad at boot
 * cannot sound the buzzer.
 */
static const struct gpio_dt_spec buzzer =
	GPIO_DT_SPEC_GET(DT_NODELABEL(buzzer), gpios);
static const struct gpio_dt_spec alarm_led =
	GPIO_DT_SPEC_GET(DT_NODELABEL(alarm_led), gpios);

static atomic_t alarm_req;

/* EN 54-3 temporal pattern: three 1 s pulses with 1 s gaps, then a 3 s
 * pause before the cycle repeats.
 */
static const struct {
	bool on;
	int32_t ms;
} pattern[] = {
	{ true, 1000 }, { false, 1000 },
	{ true, 1000 }, { false, 1000 },
	{ true, 1000 }, { false, 3000 },
};

#define ALARM_TICK_MS 100

void app_alarm_set(bool on)
{
	atomic_set(&alarm_req, on ? 1 : 0);
}

static void alarm_thread_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	size_t idx = ARRAY_SIZE(pattern) - 1;
	int32_t ms_left = 0;

	if (gpio_pin_configure_dt(&buzzer, GPIO_OUTPUT_INACTIVE) != 0 ||
	    gpio_pin_configure_dt(&alarm_led, GPIO_OUTPUT_INACTIVE) != 0) {
		printk("Alarm GPIOs not usable; local alarm disabled\n");
		return;
	}
	printk("Alarm thread started (buzzer GP42 active-low, LED GP43)\n");

	while (true) {
		k_msleep(ALARM_TICK_MS);

		bool active = atomic_get(&alarm_req) != 0;

		/* LED stays solid for as long as the alarm is active. */
		gpio_pin_set_dt(&alarm_led, active);
		if (!active) {
			gpio_pin_set_dt(&buzzer, false);
			ms_left = 0;
			continue;
		}

		ms_left -= ALARM_TICK_MS;
		if (ms_left <= 0) {
			idx = (idx + 1) % ARRAY_SIZE(pattern);
			ms_left = pattern[idx].ms;
		}
		gpio_pin_set_dt(&buzzer, pattern[idx].on);
	}
}

K_THREAD_DEFINE(alarm_thread, 1024, alarm_thread_entry, NULL, NULL, NULL, 5,
		0, 0);
