/* SPDX-License-Identifier: LGPL-2.1-or-later */
#include <libklvanc/vanc.h>
#include <libklvanc/vanc-rp207.h>

#include <errno.h>
#include <string.h>

int klvanc_rp207_decode(const uint8_t *payload, size_t size,
	struct klvanc_rp207_descriptor_s *descriptor)
{
	if (!payload || !descriptor || size < 2 ||
	    size - 2 > KLVANC_RP207_MAX_DESCRIPTOR_BYTES ||
	    payload[1] != size - 2)
		return -EINVAL;
	memset(descriptor, 0, sizeof(*descriptor));
	descriptor->tag = payload[0];
	descriptor->length = payload[1];
	memcpy(descriptor->data, payload + 2, descriptor->length);
	return 0;
}

int klvanc_rp207_generate(const struct klvanc_rp207_descriptor_s *descriptor,
	uint16_t **words, uint16_t *word_count)
{
	uint8_t payload[255];

	if (!descriptor || !words || !word_count ||
	    descriptor->length > KLVANC_RP207_MAX_DESCRIPTOR_BYTES)
		return -EINVAL;
	payload[0] = descriptor->tag;
	payload[1] = descriptor->length;
	memcpy(payload + 2, descriptor->data, descriptor->length);
	return klvanc_sdi_create_payload(0x01, 0x62, payload,
		descriptor->length + 2, words, word_count, 10);
}
