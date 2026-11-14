#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

/* Minimal UART console test for the rak11720 breakout: no modem, no
 * sensor, no storage. Boots straight into a 2 Hz print loop so the
 * console path (uart0 TX on GP39, 115200-8N1) can be probed with a
 * serial adapter at any moment after reset.
 */
int main(void)
{
	uint32_t n = 0;

	printk("*** RAK11720 UART TEST: console = uart0 TX GP39, 115200 8N1 ***\n");
	printk("*** every 500 ms one line follows; if you can read these   ***\n");
	printk("*** lines, the console path works.                         ***\n");

	while (true) {
		printk("uart-test tick %u\n", n++);
		k_sleep(K_MSEC(500));
	}

	return 0;
}
