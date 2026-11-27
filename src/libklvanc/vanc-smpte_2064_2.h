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

#ifndef LIBKLVANC_VANC_SMPTE_2064_2_H
#define LIBKLVANC_VANC_SMPTE_2064_2_H

#include <stdint.h>
#include <libklvanc/vanc-packets.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KLVANC_SMPTE_2064_2_DID 0x41
#define KLVANC_SMPTE_2064_2_SDID 0x0b
#define KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES 255

struct klvanc_context_s;

/** ST 2064-2 SDI transport of an opaque ST 2064-1 fingerprint container. */
struct klvanc_packet_smpte_2064_2_s {
	struct klvanc_packet_header_s hdr;
	uint16_t container_length;
	uint8_t container[KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES];
};

typedef int (*klvanc_smpte_2064_2_callback)(void *opaque,
	struct klvanc_context_s *ctx, struct klvanc_packet_smpte_2064_2_s *packet);

/**
 * Register an ST 2064-2 decoder callback on a context created by
 * klvanc_context_create(). Pass NULL to unregister. The packet and its
 * container are valid only for the duration of the callback.
 */
int klvanc_context_set_smpte_2064_2_callback(struct klvanc_context_s *ctx,
	klvanc_smpte_2064_2_callback callback, void *opaque);

/**
 * Wrap 1 to 255 container bytes in an ST 291-1 Type 2 ANC packet, including
 * the ADF, parity and checksum. The caller frees *words with free().
 * The caller schedules the packet on the appropriate VANC line and frame.
 * Returns 0 on success or a negative error.
 */
int klvanc_smpte_2064_2_create_words(const uint8_t *container,
	uint16_t container_length, uint16_t **words, uint16_t *word_count);

#ifdef __cplusplus
}
#endif
#endif
