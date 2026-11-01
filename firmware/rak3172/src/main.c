#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/lorawan/lorawan.h>
#include <zephyr/settings/settings.h>
#if __has_include("../local/lorawan_credentials.h")
#include "../local/lorawan_credentials.h"
#define HAS_LOCAL_CREDENTIALS 1
static uint8_t dev_eui[] = LORAWAN_DEV_EUI;
static uint8_t join_eui[] = LORAWAN_JOIN_EUI;
static uint8_t app_key[] = LORAWAN_APP_KEY;
BUILD_ASSERT(sizeof(dev_eui) == 8, "DevEUI requires 8 bytes");
BUILD_ASSERT(sizeof(join_eui) == 8, "JoinEUI requires 8 bytes");
BUILD_ASSERT(sizeof(app_key) == 16, "AppKey requires 16 bytes");
#else
#define HAS_LOCAL_CREDENTIALS 0
#endif

BUILD_ASSERT(IS_ENABLED(CONFIG_LORAWAN_NVM_SETTINGS),
             "Persistent LoRaWAN NVM required");


int main(void)
{
    const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));
    int ret;

    printk("LoRaWAN initialization test: AS923-2, Class A\n");

    if (!device_is_ready(radio)) {
        printk("ERROR: radio not ready\n");
        return 0;
    }

    ret = settings_subsys_init();
    if (ret < 0) {
        printk("ERROR: Settings/NVS init: %d\n", ret);
        return 0;
    }
    printk("Settings/NVS initialized\n");

#if HAS_LOCAL_CREDENTIALS
    ret = lorawan_set_region(LORAWAN_REGION_AS923);
    if (ret < 0) {
        printk("ERROR: region selection: %d\n", ret);
        return 0;
    }

    ret = lorawan_start();
    if (ret < 0) {
        printk("ERROR: LoRaWAN start: %d\n", ret);
        return 0;
    }

    ret = lorawan_set_class(LORAWAN_CLASS_A);
    if (ret < 0) {
        printk("ERROR: Class A selection: %d\n", ret);
        return 0;
    }

    struct lorawan_join_config join_cfg = {
        .mode = LORAWAN_ACT_OTAA,
        .dev_eui = dev_eui,
        .otaa = {
            .join_eui = join_eui,
            .app_key = app_key,
            /* LoRaWAN 1.0.x: use the same root key for both API fields. */
            .nwk_key = app_key,
        },
    };

    printk("Joining TTN over OTAA: AS923-2, Class A\n");

    ret = lorawan_join(&join_cfg);
    if (ret < 0) {
        printk("ERROR: OTAA join failed: %d\n", ret);
        return 0;
    }

    printk("OTAA join successful\n");

    uint8_t payload[] = { 't', 'e', 's', 't' };

    ret = lorawan_send(2, payload, sizeof(payload),
                       LORAWAN_MSG_UNCONFIRMED);
    if (ret < 0) {
        printk("ERROR: uplink failed: %d\n", ret);
        return 0;
    }

    printk("Unconfirmed uplink completed: FPort 2, payload test\n");
#else
    printk("No RAK3172 credentials in rak3172/local/; OTAA join skipped\n");
#endif
    return 0;
}
