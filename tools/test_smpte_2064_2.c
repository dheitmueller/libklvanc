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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "Line %d: %s\n", __LINE__, #condition); \
		exit(EXIT_FAILURE); \
	} \
} while (0)

struct received {
	unsigned int count;
	unsigned int line;
	uint16_t length;
	uint8_t container[KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES];
};

static int receive(void *opaque, struct klvanc_context_s *ctx,
	struct klvanc_packet_smpte_2064_2_s *packet)
{
	(void)ctx;
	struct received *result = opaque;
	CHECK(packet->hdr.type == VANC_TYPE_SMPTE_S2064_2);
	CHECK(packet->hdr.checksumValid);
	result->count++;
	result->line = packet->hdr.lineNr;
	result->length = packet->container_length;
	memcpy(result->container, packet->container, result->length);
	return 0;
}

int main(void)
{
	struct klvanc_context_s *ctx = NULL;
	struct received result = { 0 };
	uint8_t bytes[KLVANC_SMPTE_2064_2_MAX_CONTAINER_BYTES + 1];
	uint16_t *words = NULL;
	uint16_t word_count = 0;
	CHECK(klvanc_context_create(&ctx) == 0);
	CHECK(klvanc_context_set_smpte_2064_2_callback(ctx, receive, &result) == 0);

	/* Known one-byte wire vector, including parity and ST 291-1 checksum. */
	const uint16_t expected[] = { 0, 0x3ff, 0x3ff, 0x241, 0x10b, 0x101, 0x180, 0x1cd };
	bytes[0] = 0x80;
	CHECK(klvanc_smpte_2064_2_create_words(bytes, 1, &words, &word_count) == 0);
	CHECK(word_count == 8);
	CHECK(!memcmp(words, expected, sizeof(expected)));
	CHECK(klvanc_packet_parse(ctx, 14, words, word_count) == 1);
	CHECK(result.count == 1 && result.line == 14 &&
	      result.length == 1 && result.container[0] == 0x80);
	CHECK(klvanc_packet_parse(ctx, 14, words, 4) == 0);
	CHECK(klvanc_packet_parse(ctx, 14, words, word_count - 1) == 0);
	CHECK(result.count == 1);
	free(words);

	for (unsigned int i = 0; i < sizeof(bytes); ++i)
		bytes[i] = (uint8_t)i;
	CHECK(klvanc_smpte_2064_2_create_words(bytes, sizeof(bytes), &words, &word_count) < 0);
	CHECK(klvanc_smpte_2064_2_create_words(bytes, 0, &words, &word_count) < 0);
	CHECK(klvanc_smpte_2064_2_create_words(bytes, sizeof(bytes) - 1, &words, &word_count) == 0);
	CHECK(word_count == sizeof(bytes) + 6);
	CHECK(klvanc_packet_parse(ctx, 25, words, word_count) == 1);
	CHECK(result.count == 2 && result.line == 25 &&
	      result.length == sizeof(bytes) - 1 && !memcmp(bytes, result.container, result.length));
	words[word_count - 1] ^= 1;
	CHECK(klvanc_packet_parse(ctx, 25, words, word_count) == 1);
	CHECK(result.count == 2 && ctx->checksum_failures == 1);
	/* Corrupt parity while preserving complementary bit 9 and a valid checksum. */
	words[6] ^= 0x300;
	words[word_count - 1] = klvanc_checksum_calculate(words + 3, word_count - 4);
	CHECK(klvanc_packet_parse(ctx, 25, words, word_count) == 1);
	CHECK(result.count == 2 && ctx->checksum_failures == 1);
	free(words);

	CHECK(klvanc_context_set_smpte_2064_2_callback(ctx, NULL, NULL) == 0);
	CHECK(klvanc_smpte_2064_2_create_words(bytes, 1, &words, &word_count) == 0);
	CHECK(klvanc_packet_parse(ctx, 14, words, word_count) == 1);
	CHECK(result.count == 2);
	free(words);
	klvanc_context_destroy(ctx);
	return 0;
}
