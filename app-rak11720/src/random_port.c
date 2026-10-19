#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <sx126x.h>

/* Seed ChaCha20 from the SX1262 before the modem takes ownership of it.
 * Subsequent random requests do not interrupt the radio.
 */
static uint32_t state[16];
static uint8_t block[64];
static size_t block_offset = sizeof(block);
static bool seeded;
static struct k_spinlock rng_lock;

static uint32_t rotl32(uint32_t value, unsigned int bits)
{
	return (value << bits) | (value >> (32U - bits));
}

#define QR(a, b, c, d)                       \
	do {                                    \
		a += b; d ^= a; d = rotl32(d, 16); \
		c += d; b ^= c; b = rotl32(b, 12); \
		a += b; d ^= a; d = rotl32(d, 8);  \
		c += d; b ^= c; b = rotl32(b, 7);  \
	} while (false)

static void next_block(void)
{
	uint32_t words[16];

	memcpy(words, state, sizeof(words));
	for (int round = 0; round < 10; ++round) {
		QR(words[0], words[4], words[8], words[12]);
		QR(words[1], words[5], words[9], words[13]);
		QR(words[2], words[6], words[10], words[14]);
		QR(words[3], words[7], words[11], words[15]);
		QR(words[0], words[5], words[10], words[15]);
		QR(words[1], words[6], words[11], words[12]);
		QR(words[2], words[7], words[8], words[13]);
		QR(words[3], words[4], words[9], words[14]);
	}
	for (int i = 0; i < 16; ++i) {
		words[i] += state[i];
		for (int byte = 0; byte < 4; ++byte) {
			block[i * 4 + byte] = (uint8_t)(words[i] >> (8 * byte));
		}
	}
	if (++state[12] == 0) {
		++state[13];
	}
	block_offset = 0;
	memset(words, 0, sizeof(words));
}

int random_port_init(const struct device *radio)
{
	uint32_t seed[8];
	uint32_t diff = 0;

	if (sx126x_set_pkt_type(radio, SX126X_PKT_TYPE_LORA) != SX126X_STATUS_OK ||
	    sx126x_get_random_numbers(radio, seed, 8) != SX126X_STATUS_OK) {
		return -EIO;
	}
	for (int i = 1; i < 8; ++i) {
		diff |= seed[i] ^ seed[0];
	}
	if (diff == 0) {
		memset(seed, 0, sizeof(seed));
		return -EIO;
	}
	state[0] = 0x61707865U;
	state[1] = 0x3320646eU;
	state[2] = 0x79622d32U;
	state[3] = 0x6b206574U;
	memcpy(&state[4], seed, sizeof(seed));
	memset(&state[12], 0, 4 * sizeof(uint32_t));
	memset(seed, 0, sizeof(seed));
	seeded = true;
	return 0;
}

void z_impl_sys_rand_get(void *dst, size_t len)
{
	uint8_t *out = dst;

	if (!seeded) {
		printk("LBM RNG used before seed\n");
		k_panic();
	}
	k_spinlock_key_t key = k_spin_lock(&rng_lock);
	while (len > 0) {
		if (block_offset == sizeof(block)) {
			next_block();
		}
		size_t copy = MIN(len, sizeof(block) - block_offset);
		memcpy(out, block + block_offset, copy);
		block_offset += copy;
		out += copy;
		len -= copy;
	}
	k_spin_unlock(&rng_lock, key);
}
