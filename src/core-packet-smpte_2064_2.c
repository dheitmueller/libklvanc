/*
 * Copyright (c) 2026 Kernel Labs Inc. All Rights Reserved
 *
 * Address: Kernel Labs Inc., PO Box 745, St James, NY. 11780
 * Contact: sales@kernellabs.com
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include <libklvanc/vanc.h>
#include "core-private.h"

#include <stdlib.h>

int klvanc_context_set_smpte_2064_2_callback(struct klvanc_context_s *ctx,
	klvanc_smpte_2064_2_callback callback, void *opaque)
{
	if (!ctx)
		return -EINVAL;

	ctx->smpte_2064_2_callback = callback;
	ctx->smpte_2064_2_opaque = opaque;
	return 0;
}

int klvanc_smpte_2064_2_create_words(const uint8_t *container,
	uint16_t container_length, uint16_t **words, uint16_t *word_count)
{
	if (!container || !container_length ||
	    container_length > KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES ||
	    !words || !word_count)
		return -EINVAL;

	return klvanc_sdi_create_payload(KLVANC_SMPTE_2064_2_SDID,
		KLVANC_SMPTE_2064_2_DID, container, container_length,
		words, word_count, 10);
}

static int valid_anc_word(uint16_t word)
{
	return word <= 0x3ff && ((word ^ (word >> 1)) & 0x100) &&
		!__builtin_parity(word & 0x1ff);
}

int parse_SMPTE_2064_2(struct klvanc_context_s *ctx,
	struct klvanc_packet_header_s *hdr, void **decoded)
{
	const uint16_t length = hdr->payloadLengthWords;
	if (!length || length > KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES ||
	    hdr->adf[0] != 0 || hdr->adf[1] != 0x3ff || hdr->adf[2] != 0x3ff)
		return -EINVAL;

	for (unsigned int i = 3; i < length + 6u; ++i) {
		if (!valid_anc_word(hdr->raw[i]))
			return -EINVAL;
	}

	if (!ctx->smpte_2064_2_callback && ctx->verbose != 2)
		return 0;

	struct klvanc_packet_smpte_2064_2_s *packet = calloc(1, sizeof(*packet));
	if (!packet)
		return -ENOMEM;

	packet->hdr = *hdr;
	packet->container_length = length;
	for (unsigned int i = 0; i < length; ++i)
		packet->container[i] = (uint8_t)hdr->payload[i];

	if (ctx->smpte_2064_2_callback)
		ctx->smpte_2064_2_callback(ctx->smpte_2064_2_opaque, ctx, packet);

	*decoded = packet;
	return 0;
}

int dump_SMPTE_2064_2(struct klvanc_context_s *ctx, void *opaque)
{
	struct klvanc_packet_smpte_2064_2_s *packet = opaque;
	PRINT_DEBUG("ST 2064-2 fingerprint container: %u bytes\n",
		(unsigned int)packet->container_length);
	return 0;
}
