#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/kernel.h>
#include <zephyr/kvss/nvs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/printk.h>

#include <smtc_modem_hal.h>

static struct nvs_fs fs;
static bool mounted;

int storage_port_init(void)
{
	struct flash_pages_info page;
	int rc;

	fs.flash_device = PARTITION_DEVICE(storage_partition);
	fs.offset = PARTITION_OFFSET(storage_partition);
	if (!device_is_ready(fs.flash_device)) {
		return -ENODEV;
	}
	rc = flash_get_page_info_by_offs(fs.flash_device, fs.offset, &page);
	if (rc != 0 || page.size == 0 ||
	    PARTITION_SIZE(storage_partition) % page.size != 0) {
		return -EINVAL;
	}
	fs.sector_size = page.size;
	fs.sector_count = PARTITION_SIZE(storage_partition) / page.size;
	if (fs.sector_count < 2) {
		return -ENOSPC;
	}
	rc = nvs_mount(&fs);
	mounted = (rc == 0);
	return rc;
}

static uint16_t context_id(modem_context_type_t type, uint32_t offset)
{
	/* One LBM stack is compiled. FUOTA and store-and-forward are disabled. */
	if (offset != 0 || type > CONTEXT_SECURE_ELEMENT) {
		printk("Unsupported LBM context type=%d offset=%u\n", type, offset);
		k_panic();
	}
	return 0x100U + (uint16_t)type;
}

void __wrap_smtc_modem_hal_context_restore(modem_context_type_t type, uint32_t offset,
					   uint8_t *buffer, uint32_t size)
{
	int rc;

	if (!mounted || buffer == NULL || size == 0) {
		k_panic();
	}
	memset(buffer, 0xff, size);
	rc = nvs_read(&fs, context_id(type, offset), buffer, size);
	if (rc == -ENOENT) {
		return;
	}
	if (rc != (int)size) {
		printk("LBM context read failed: %d\n", rc);
		k_panic();
	}
}

void __wrap_smtc_modem_hal_context_store(modem_context_type_t type, uint32_t offset,
					 const uint8_t *buffer, uint32_t size)
{
	int rc;

	if (!mounted || buffer == NULL || size == 0) {
		k_panic();
	}
	rc = nvs_write(&fs, context_id(type, offset), buffer, size);
	if (rc < 0) {
		printk("LBM context write failed: %d\n", rc);
		k_panic();
	}
}
