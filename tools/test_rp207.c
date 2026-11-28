/* SPDX-License-Identifier: LGPL-2.1-or-later */
#include <libklvanc/vanc.h>
#include <libklvanc/vanc-rp207.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expression) do { \
	if (!(expression)) { \
		fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #expression); \
		exit(EXIT_FAILURE); \
	} \
} while (0)

struct round_trip {
	const uint8_t *payload;
	size_t size;
	unsigned packets;
};

static int verify_packet(void *opaque, struct klvanc_context_s *ctx,
	struct klvanc_packet_header_s *packet)
{
	struct round_trip *expected = opaque;
	struct klvanc_rp207_descriptor_s decoded;
	uint8_t payload[255];

	(void)ctx;
	CHECK(packet->did == 0x62 && packet->dbnsdid == 0x01);
	CHECK(packet->checksumValid);
	CHECK(packet->payloadLengthWords == expected->size);
	for (size_t i = 0; i < expected->size; i++)
		payload[i] = packet->payload[i] & 0xff;
	CHECK(!memcmp(payload, expected->payload, expected->size));
	CHECK(klvanc_rp207_decode(payload, expected->size, &decoded) == 0);
	CHECK(decoded.tag == expected->payload[0]);
	CHECK(decoded.length == expected->payload[1]);
	CHECK(!memcmp(decoded.data, expected->payload + 2, decoded.length));
	expected->packets++;
	return 0;
}

static void test_round_trip(const uint8_t *payload, size_t size)
{
	struct klvanc_rp207_descriptor_s descriptor;
	uint16_t *words = NULL, count = 0;
	struct klvanc_context_s *ctx = NULL;
	struct klvanc_callbacks_s callbacks = { .all = verify_packet };
	struct round_trip expected = { .payload = payload, .size = size };

	CHECK(klvanc_rp207_decode(payload, size, &descriptor) == 0);
	CHECK(klvanc_rp207_generate(&descriptor, &words, &count) == 0);
	CHECK(count == size + 7);
	CHECK(words[0] == 0 && words[1] == 0x3ff && words[2] == 0x3ff);
	CHECK(klvanc_checksum_is_valid(words + 3, count - 3));
	for (unsigned i = 3; i + 1u < count; i++) {
		CHECK(__builtin_parity(words[i] & 0x1ff) == 0);
		CHECK((words[i] & 0x300) == 0x100 || (words[i] & 0x300) == 0x200);
	}

	CHECK(klvanc_context_create(&ctx) == 0);
	ctx->callbacks = &callbacks;
	ctx->callback_context = &expected;
	CHECK(klvanc_packet_parse(ctx, 10, words, count) == 1);
	CHECK(expected.packets == 1);
	klvanc_context_destroy(ctx);
	free(words);
}

static void test_invalid_lengths(void)
{
	struct klvanc_rp207_descriptor_s descriptor = { .length = 254 };
	const uint8_t short_header[] = { 0xad };
	const uint8_t truncated[] = { 0xad, 2, 0x53 };
	const uint8_t trailing[] = { 0xaa, 0, 0xff };
	uint8_t oversize[256] = { 0xad, 254 };
	uint16_t *words = NULL, count = 0;

	CHECK(klvanc_rp207_decode(short_header, sizeof(short_header), &descriptor) < 0);
	CHECK(klvanc_rp207_decode(truncated, sizeof(truncated), &descriptor) < 0);
	CHECK(klvanc_rp207_decode(trailing, sizeof(trailing), &descriptor) < 0);
	CHECK(klvanc_rp207_decode(oversize, sizeof(oversize), &descriptor) < 0);
	CHECK(klvanc_rp207_generate(&descriptor, &words, &count) < 0);
}

int main(void)
{
	/* Synthetic Sencore private descriptor. The Source ID is opaque data. */
	const uint8_t sencore[] = {
		0xad, 21, 'S', 'E', 'N', '1', 4,
		'T', 'e', 's', 't', ' ', 'S', 'o', 'u', 'r', 'c', 'e', 0, 0, 0, 0, 1,
	};
	const uint8_t empty_descriptor[] = { 0xaa, 0 };
	uint8_t maximum[255] = { 0xf1, KLVANC_RP207_MAX_DESCRIPTOR_BYTES };

	for (size_t i = 2; i < sizeof(maximum); i++)
		maximum[i] = (uint8_t)i;
	test_round_trip(sencore, sizeof(sencore));
	test_round_trip(empty_descriptor, sizeof(empty_descriptor));
	test_round_trip(maximum, sizeof(maximum));
	test_invalid_lengths();
	return EXIT_SUCCESS;
}
