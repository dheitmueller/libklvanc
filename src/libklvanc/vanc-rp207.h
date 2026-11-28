/* SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef KLVANC_VANC_RP207_H
#define KLVANC_VANC_RP207_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KLVANC_RP207_MAX_DESCRIPTOR_BYTES 253

struct klvanc_rp207_descriptor_s {
	uint8_t tag;
	uint8_t length;
	uint8_t data[KLVANC_RP207_MAX_DESCRIPTOR_BYTES];
};

/* Parse the UDW bytes of a validated RP 207 ANC packet. */
int klvanc_rp207_decode(const uint8_t *payload, size_t size,
	struct klvanc_rp207_descriptor_s *descriptor);

/* Generate ST 291 ANC words with DID 0x62 and SDID 0x01.
 * The caller owns the returned words and releases them with free(). */
int klvanc_rp207_generate(const struct klvanc_rp207_descriptor_s *descriptor,
	uint16_t **words, uint16_t *word_count);

#ifdef __cplusplus
}
#endif
#endif
