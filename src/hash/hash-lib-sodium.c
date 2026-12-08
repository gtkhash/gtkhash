/*
 *   Copyright (C) 2007-2026 Tristan Heaven <tristan@tristanheaven.net>
 *
 *   This file is part of GtkHash.
 *
 *   GtkHash is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation, either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   GtkHash is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with GtkHash. If not, see <https://gnu.org/licenses/gpl-2.0.txt>.
 */

#ifdef HAVE_CONFIG_H
	#include "config.h"
#endif

#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <sodium.h>

#include "hash-lib.h"
#include "hash-func.h"

HASH_LIB_DECL(sodium)

#define LIB_DATA ((union hash_lib_sodium_u *)func->lib_data)

union hash_lib_sodium_u {
	crypto_generichash_state blake2b;
#ifdef HAVE_SODIUM_SHA2
	crypto_hash_sha256_state sha256;
	crypto_hash_sha512_state sha512;
#endif
#ifdef HAVE_SODIUM_SHA3
	crypto_hash_sha3256_state sha3_256;
	crypto_hash_sha3512_state sha3_512;
#endif
};

bool gtkhash_hash_lib_sodium_is_supported(const enum hash_func_e id)
{
	if (sodium_init() < 0)
		return false;

	switch (id) {
		case HASH_FUNC_BLAKE2B:
#ifdef HAVE_SODIUM_SHA2
		case HASH_FUNC_SHA256:
		case HASH_FUNC_SHA512:
#endif
#ifdef HAVE_SODIUM_SHA3
		case HASH_FUNC_SHA3_256:
		case HASH_FUNC_SHA3_512:
#endif
			return true;
		default:
			return false;
	}
}

void gtkhash_hash_lib_sodium_start(struct hash_func_s *func)
{
	func->lib_data = g_new(union hash_lib_sodium_u, 1);

	switch (func->id) {
		case HASH_FUNC_BLAKE2B:
			crypto_generichash_init(&LIB_DATA->blake2b, NULL, 0, func->digest_size);
			break;
#ifdef HAVE_SODIUM_SHA2
		case HASH_FUNC_SHA256:
			crypto_hash_sha256_init(&LIB_DATA->sha256);
			break;
		case HASH_FUNC_SHA512:
			crypto_hash_sha512_init(&LIB_DATA->sha512);
			break;
#endif
#ifdef HAVE_SODIUM_SHA3
		case HASH_FUNC_SHA3_256:
			crypto_hash_sha3256_init(&LIB_DATA->sha3_256);
			break;
		case HASH_FUNC_SHA3_512:
			crypto_hash_sha3512_init(&LIB_DATA->sha3_512);
			break;
#endif
		default:
			g_assert_not_reached();
	}
}

void gtkhash_hash_lib_sodium_update(struct hash_func_s *func, const uint8_t *buffer,
	const size_t size)
{
	switch (func->id) {
		case HASH_FUNC_BLAKE2B:
			crypto_generichash_update(&LIB_DATA->blake2b, buffer, size);
			break;
#ifdef HAVE_SODIUM_SHA2
		case HASH_FUNC_SHA256:
			crypto_hash_sha256_update(&LIB_DATA->sha256, buffer, size);
			break;
		case HASH_FUNC_SHA512:
			crypto_hash_sha512_update(&LIB_DATA->sha512, buffer, size);
			break;
#endif
#ifdef HAVE_SODIUM_SHA3
		case HASH_FUNC_SHA3_256:
			crypto_hash_sha3256_update(&LIB_DATA->sha3_256, buffer, size);
			break;
		case HASH_FUNC_SHA3_512:
			crypto_hash_sha3512_update(&LIB_DATA->sha3_512, buffer, size);
			break;
#endif
		default:
			g_assert_not_reached();
	}
}

void gtkhash_hash_lib_sodium_stop(struct hash_func_s *func)
{
	g_free(LIB_DATA);
}

uint8_t *gtkhash_hash_lib_sodium_finish(struct hash_func_s *func, size_t *size)
{
	uint8_t *digest = g_malloc(func->digest_size);

	switch (func->id) {
		case HASH_FUNC_BLAKE2B:
			crypto_generichash_final(&LIB_DATA->blake2b, digest, func->digest_size);
			break;
#ifdef HAVE_SODIUM_SHA2
		case HASH_FUNC_SHA256:
			crypto_hash_sha256_final(&LIB_DATA->sha256, digest);
			break;
		case HASH_FUNC_SHA512:
			crypto_hash_sha512_final(&LIB_DATA->sha512, digest);
			break;
#endif
#ifdef HAVE_SODIUM_SHA3
		case HASH_FUNC_SHA3_256:
			crypto_hash_sha3256_final(&LIB_DATA->sha3_256, digest);
			break;
		case HASH_FUNC_SHA3_512:
			crypto_hash_sha3512_final(&LIB_DATA->sha3_512, digest);
			break;
#endif
		default:
			g_assert_not_reached();
	}

	g_free(LIB_DATA);

	*size = func->digest_size;
	return digest;
}
