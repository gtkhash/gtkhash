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

#include <string.h>
#include <glib.h>

#include "test.h"
#include "hash.h"
#include "uri-digest.h"

#include "check.c"

#define DIGEST_HEX_7   "0aA0aA0"
#define DIGEST_HEX_8   "0aA0aA0a"
#define DIGEST_HEX_9   "0aA0aA0aA"
#define DIGEST_HEX_16  DIGEST_HEX_8  DIGEST_HEX_8
#define DIGEST_HEX_32  DIGEST_HEX_16 DIGEST_HEX_16
#define DIGEST_HEX_40  DIGEST_HEX_32 DIGEST_HEX_8
#define DIGEST_HEX_48  DIGEST_HEX_32 DIGEST_HEX_16
#define DIGEST_HEX_56  DIGEST_HEX_40 DIGEST_HEX_16
#define DIGEST_HEX_64  DIGEST_HEX_32 DIGEST_HEX_32
#define DIGEST_HEX_96  DIGEST_HEX_64 DIGEST_HEX_32
#define DIGEST_HEX_128 DIGEST_HEX_64 DIGEST_HEX_64

#define FILENAME     " ; a ) \\ b / ✅ \t"
#define FILENAME_ESC " ; a ) \\\\ b / ✅ \t"

static const struct test_parse_data_s {
	const char *name;           // test name
	const char *line;           // test line
	enum check_format_e format; // expected format, or CHECK_FORMAT_INVALID
	enum hash_func_e id;        // expected FUNCTION, or HASH_FUNC_INVALID
	const char *filename;       // expected FILENAME
	const char *digest;         // expected DIGEST
} test_parse_data[] = {
	//
	// CHECK_FORMAT_BSD: GNU coreutils `cksum --tag` output
	//
	{ "cksum-tag-blake2b",     "BLAKE2b (" FILENAME ") = " DIGEST_HEX_128,    CHECK_FORMAT_BSD, HASH_FUNC_BLAKE2B,  FILENAME, DIGEST_HEX_128 },
	// Not implemented
	{ "cksum-tag-blake2b-256", "BLAKE2b-256 (" FILENAME ") = " DIGEST_HEX_64, CHECK_FORMAT_BSD, HASH_FUNC_INVALID,  FILENAME, DIGEST_HEX_64 },
	{ "cksum-tag-md5",         "MD5 (" FILENAME ") = " DIGEST_HEX_32,         CHECK_FORMAT_BSD, HASH_FUNC_MD5,      FILENAME, DIGEST_HEX_32 },
	{ "cksum-tag-sha1",        "SHA1 (" FILENAME ") = " DIGEST_HEX_40,        CHECK_FORMAT_BSD, HASH_FUNC_SHA1,     FILENAME, DIGEST_HEX_40 },
	{ "cksum-tag-sha224",      "SHA224 (" FILENAME ") = " DIGEST_HEX_56,      CHECK_FORMAT_BSD, HASH_FUNC_SHA224,   FILENAME, DIGEST_HEX_56 },
	{ "cksum-tag-sha256",      "SHA256 (" FILENAME ") = " DIGEST_HEX_64,      CHECK_FORMAT_BSD, HASH_FUNC_SHA256,   FILENAME, DIGEST_HEX_64 },
	{ "cksum-tag-sha384",      "SHA384 (" FILENAME ") = " DIGEST_HEX_96,      CHECK_FORMAT_BSD, HASH_FUNC_SHA384,   FILENAME, DIGEST_HEX_96 },
	{ "cksum-tag-sha512",      "SHA512 (" FILENAME ") = " DIGEST_HEX_128,     CHECK_FORMAT_BSD, HASH_FUNC_SHA512,   FILENAME, DIGEST_HEX_128 },
	{ "cksum-tag-sha3-224",    "SHA3-224 (" FILENAME ") = " DIGEST_HEX_56,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_224, FILENAME, DIGEST_HEX_56 },
	{ "cksum-tag-sha3-256",    "SHA3-256 (" FILENAME ") = " DIGEST_HEX_64,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_256, FILENAME, DIGEST_HEX_64 },
	{ "cksum-tag-sha3-384",    "SHA3-384 (" FILENAME ") = " DIGEST_HEX_96,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_384, FILENAME, DIGEST_HEX_96 },
	{ "cksum-tag-sha3-512",    "SHA3-512 (" FILENAME ") = " DIGEST_HEX_128,   CHECK_FORMAT_BSD, HASH_FUNC_SHA3_512, FILENAME, DIGEST_HEX_128 },
	{ "cksum-tag-sm3",         "SM3 (" FILENAME ") = " DIGEST_HEX_64,         CHECK_FORMAT_BSD, HASH_FUNC_SM3,      FILENAME, DIGEST_HEX_64 },

	//
	// CHECK_FORMAT_BSD: `openssl dgst` output
	//
	{ "openssl-blake2b-512", "BLAKE2B-512(" FILENAME ")= " DIGEST_HEX_128, CHECK_FORMAT_BSD, HASH_FUNC_BLAKE2B,   FILENAME, DIGEST_HEX_128 },
	{ "openssl-blake2s-256", "BLAKE2S-256(" FILENAME ")= " DIGEST_HEX_64,  CHECK_FORMAT_BSD, HASH_FUNC_BLAKE2S,   FILENAME, DIGEST_HEX_64 },
	{ "openssl-md4",         "MD4(" FILENAME ")= " DIGEST_HEX_32,          CHECK_FORMAT_BSD, HASH_FUNC_MD4,       FILENAME, DIGEST_HEX_32 },
	{ "openssl-md5",         "MD5(" FILENAME ")= " DIGEST_HEX_32,          CHECK_FORMAT_BSD, HASH_FUNC_MD5,       FILENAME, DIGEST_HEX_32 },
	{ "openssl-mdc2",        "MDC2(" FILENAME ")= " DIGEST_HEX_32,         CHECK_FORMAT_BSD, HASH_FUNC_MDC2,      FILENAME, DIGEST_HEX_32 },
	{ "openssl-ripemd160",   "RIPEMD-160(" FILENAME ")= " DIGEST_HEX_40,   CHECK_FORMAT_BSD, HASH_FUNC_RIPEMD160, FILENAME, DIGEST_HEX_40 },
	{ "openssl-sha1",        "SHA1(" FILENAME ")= " DIGEST_HEX_40,         CHECK_FORMAT_BSD, HASH_FUNC_SHA1,      FILENAME, DIGEST_HEX_40 },
	{ "openssl-sha2-224",    "SHA2-224(" FILENAME ")= " DIGEST_HEX_56,     CHECK_FORMAT_BSD, HASH_FUNC_SHA224,    FILENAME, DIGEST_HEX_56 },
	{ "openssl-sha2-256",    "SHA2-256(" FILENAME ")= " DIGEST_HEX_64,     CHECK_FORMAT_BSD, HASH_FUNC_SHA256,    FILENAME, DIGEST_HEX_64 },
	{ "openssl-sha2-384",    "SHA2-384(" FILENAME ")= " DIGEST_HEX_96,     CHECK_FORMAT_BSD, HASH_FUNC_SHA384,    FILENAME, DIGEST_HEX_96 },
	{ "openssl-sha2-512",    "SHA2-512(" FILENAME ")= " DIGEST_HEX_128,    CHECK_FORMAT_BSD, HASH_FUNC_SHA512,    FILENAME, DIGEST_HEX_128 },
	{ "openssl-sha3-224",    "SHA3-224(" FILENAME ")= " DIGEST_HEX_56,     CHECK_FORMAT_BSD, HASH_FUNC_SHA3_224,  FILENAME, DIGEST_HEX_56 },
	{ "openssl-sha3-256",    "SHA3-256(" FILENAME ")= " DIGEST_HEX_64,     CHECK_FORMAT_BSD, HASH_FUNC_SHA3_256,  FILENAME, DIGEST_HEX_64 },
	{ "openssl-sha3-384",    "SHA3-384(" FILENAME ")= " DIGEST_HEX_96,     CHECK_FORMAT_BSD, HASH_FUNC_SHA3_384,  FILENAME, DIGEST_HEX_96 },
	{ "openssl-sha3-512",    "SHA3-512(" FILENAME ")= " DIGEST_HEX_128,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_512,  FILENAME, DIGEST_HEX_128 },
	{ "openssl-sm3",         "SM3(" FILENAME ")= " DIGEST_HEX_64,          CHECK_FORMAT_BSD, HASH_FUNC_SM3,       FILENAME, DIGEST_HEX_64 },
	{ "openssl-whirlpool",   "WHIRLPOOL(" FILENAME ")= " DIGEST_HEX_128,   CHECK_FORMAT_BSD, HASH_FUNC_WHIRLPOOL, FILENAME, DIGEST_HEX_128 },

	//
	// CHECK_FORMAT_BSD: `rhash --bsd` output
	//
	{ "rhash-bsd-blake2b",    "BLAKE2b (" FILENAME ") = " DIGEST_HEX_128,    CHECK_FORMAT_BSD, HASH_FUNC_BLAKE2B,     FILENAME, DIGEST_HEX_128 },
	{ "rhash-bsd-blake2s",    "BLAKE2s (" FILENAME ") = " DIGEST_HEX_64,     CHECK_FORMAT_BSD, HASH_FUNC_BLAKE2S,     FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-blake3",     "BLAKE3 (" FILENAME ") = " DIGEST_HEX_64,      CHECK_FORMAT_BSD, HASH_FUNC_BLAKE3,      FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-crc32",      "CRC32 (" FILENAME ") = " DIGEST_HEX_8,        CHECK_FORMAT_BSD, HASH_FUNC_CRC32,       FILENAME, DIGEST_HEX_8 },
	{ "rhash-bsd-gost94",     "GOST94 (" FILENAME ") = " DIGEST_HEX_64,      CHECK_FORMAT_BSD, HASH_FUNC_GOST94,      FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-md4",        "MD4   (" FILENAME ") = " DIGEST_HEX_32,       CHECK_FORMAT_BSD, HASH_FUNC_MD4,         FILENAME, DIGEST_HEX_32 },
	{ "rhash-bsd-md5",        "MD5   (" FILENAME ") = " DIGEST_HEX_32,       CHECK_FORMAT_BSD, HASH_FUNC_MD5,         FILENAME, DIGEST_HEX_32 },
	{ "rhash-bsd-rmd160",     "RMD160 (" FILENAME ") = " DIGEST_HEX_40,      CHECK_FORMAT_BSD, HASH_FUNC_RIPEMD160,   FILENAME, DIGEST_HEX_40 },
	{ "rhash-bsd-sha1",       "SHA1  (" FILENAME ") = " DIGEST_HEX_40,       CHECK_FORMAT_BSD, HASH_FUNC_SHA1,        FILENAME, DIGEST_HEX_40 },
	{ "rhash-bsd-sha224",     "SHA224 (" FILENAME ") = " DIGEST_HEX_56,      CHECK_FORMAT_BSD, HASH_FUNC_SHA224,      FILENAME, DIGEST_HEX_56 },
	{ "rhash-bsd-sha256",     "SHA256 (" FILENAME ") = " DIGEST_HEX_64,      CHECK_FORMAT_BSD, HASH_FUNC_SHA256,      FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-sha384",     "SHA384 (" FILENAME ") = " DIGEST_HEX_96,      CHECK_FORMAT_BSD, HASH_FUNC_SHA384,      FILENAME, DIGEST_HEX_96 },
	{ "rhash-bsd-sha512",     "SHA512 (" FILENAME ") = " DIGEST_HEX_128,     CHECK_FORMAT_BSD, HASH_FUNC_SHA512,      FILENAME, DIGEST_HEX_128 },
	{ "rhash-bsd-sha3-224",   "SHA3-224 (" FILENAME ") = " DIGEST_HEX_56,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_224,    FILENAME, DIGEST_HEX_56 },
	{ "rhash-bsd-sha3-256",   "SHA3-256 (" FILENAME ") = " DIGEST_HEX_64,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_256,    FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-sha3-384",   "SHA3-384 (" FILENAME ") = " DIGEST_HEX_96,    CHECK_FORMAT_BSD, HASH_FUNC_SHA3_384,    FILENAME, DIGEST_HEX_96 },
	{ "rhash-bsd-sha3-512",   "SHA3-512 (" FILENAME ") = " DIGEST_HEX_128,   CHECK_FORMAT_BSD, HASH_FUNC_SHA3_512,    FILENAME, DIGEST_HEX_128 },
	{ "rhash-bsd-gost12-256", "GOST12-256 (" FILENAME ") = " DIGEST_HEX_64,  CHECK_FORMAT_BSD, HASH_FUNC_STREEBOG256, FILENAME, DIGEST_HEX_64 },
	{ "rhash-bsd-gost12-512", "GOST12-512 (" FILENAME ") = " DIGEST_HEX_128, CHECK_FORMAT_BSD, HASH_FUNC_STREEBOG512, FILENAME, DIGEST_HEX_128 },
	{ "rhash-bsd-tiger",      "TIGER (" FILENAME ") = " DIGEST_HEX_48,       CHECK_FORMAT_BSD, HASH_FUNC_TIGER,       FILENAME, DIGEST_HEX_48 },
	{ "rhash-bsd-whirlpool",  "WHIRLPOOL (" FILENAME ") = " DIGEST_HEX_128,  CHECK_FORMAT_BSD, HASH_FUNC_WHIRLPOOL,   FILENAME, DIGEST_HEX_128 },

	//
	// CHECK_FORMAT_BSD: Accepted variants
	//
	{ "bsd-lower-func-name",   "md5 (" FILENAME ") = " DIGEST_HEX_32,        CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME,      DIGEST_HEX_32 },
	{ "bsd-leading-space",    " MD5 (" FILENAME ") = " DIGEST_HEX_32,        CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME,      DIGEST_HEX_32 },
	{ "bsd-leading-tab",     "\tMD5 (" FILENAME ") = " DIGEST_HEX_32,        CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME,      DIGEST_HEX_32 },
	{ "bsd-escaped",         "\\MD5 (" FILENAME_ESC ") = " DIGEST_HEX_32,    CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME,      DIGEST_HEX_32 },
	{ "bsd-escaped-lf",      "\\MD5 (" FILENAME_ESC "\\n) = " DIGEST_HEX_32, CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME "\n", DIGEST_HEX_32 },
	{ "bsd-dos-line-ending",   "MD5 (" FILENAME ") = " DIGEST_HEX_32 "\r",   CHECK_FORMAT_BSD, HASH_FUNC_MD5, FILENAME,      DIGEST_HEX_32 },

	//
	// CHECK_FORMAT_GNU: `md5sum` output
	//
	{ "md5sum-text",   DIGEST_HEX_32 "  " FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_32 },
	{ "md5sum-binary", DIGEST_HEX_32 " *" FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_32 },

	//
	// CHECK_FORMAT_GNU: `sha1sum` output
	//
	{ "sha1sum-text",   DIGEST_HEX_40 "  " FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_40 },
	{ "sha1sum-binary", DIGEST_HEX_40 " *" FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_40 },

	//
	// CHECK_FORMAT_GNU: `sha256sum` output
	//
	{ "sha256sum-text",   DIGEST_HEX_64 "  " FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_64 },
	{ "sha256sum-binary", DIGEST_HEX_64 " *" FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_64 },

	//
	// CHECK_FORMAT_GNU: `sha512sum` output
	//
	{ "sha512sum-text",   DIGEST_HEX_128 "  " FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_128 },
	{ "sha512sum-binary", DIGEST_HEX_128 " *" FILENAME, CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_128 },

	//
	// CHECK_FORMAT_GNU: Accepted variants
	//
	{ "gnu-leading-space",    " " DIGEST_HEX_64 "  "  FILENAME,           CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME,      DIGEST_HEX_64 },
	{ "gnu-leading-tab",     "\t" DIGEST_HEX_64 "  "  FILENAME,           CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME,      DIGEST_HEX_64 },
	{ "gnu-escaped",         "\\" DIGEST_HEX_64 "  "  FILENAME_ESC,       CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME,      DIGEST_HEX_64 },
	{ "gnu-escaped-lf",      "\\" DIGEST_HEX_64 "  "  FILENAME_ESC "\\n", CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME "\n", DIGEST_HEX_64 },
	{ "gnu-dos-line-ending",      DIGEST_HEX_64 "  "  FILENAME "\r",      CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME,      DIGEST_HEX_64 },
	{ "gnu-tab-separator",        DIGEST_HEX_64 "\t " FILENAME,           CHECK_FORMAT_GNU, HASH_FUNC_INVALID, FILENAME,      DIGEST_HEX_64 },
	{ "gnu-min-line",             DIGEST_HEX_8  "  "  "_",                CHECK_FORMAT_GNU, HASH_FUNC_INVALID, "_",           DIGEST_HEX_8 },
	{ "gnu-or-sfv",               DIGEST_HEX_32 "  "  DIGEST_HEX_8,       CHECK_FORMAT_GNU, HASH_FUNC_INVALID, DIGEST_HEX_8,  DIGEST_HEX_32 },

	//
	// CHECK_FORMAT_SFV: `cksfv` output
	//
	{ "cksfv", FILENAME " " DIGEST_HEX_8, CHECK_FORMAT_SFV, HASH_FUNC_INVALID, FILENAME, DIGEST_HEX_8 },

	//
	// CHECK_FORMAT_SFV: Accepted variants
	//
	{ "sfv-trailing-space",     FILENAME " "  DIGEST_HEX_8 " ",  CHECK_FORMAT_SFV, HASH_FUNC_INVALID,      FILENAME, DIGEST_HEX_8 },
	{ "sfv-trailing-tab",       FILENAME " "  DIGEST_HEX_8 "\t", CHECK_FORMAT_SFV, HASH_FUNC_INVALID,      FILENAME, DIGEST_HEX_8 },
	{ "sfv-dos-line-ending",    FILENAME " "  DIGEST_HEX_8 "\r", CHECK_FORMAT_SFV, HASH_FUNC_INVALID,      FILENAME, DIGEST_HEX_8 },
	{ "sfv-tab-separator",      FILENAME "\t" DIGEST_HEX_8,      CHECK_FORMAT_SFV, HASH_FUNC_INVALID,      FILENAME, DIGEST_HEX_8 },
	{ "sfv-no-unescape",   "\\" FILENAME " "  DIGEST_HEX_8,      CHECK_FORMAT_SFV, HASH_FUNC_INVALID, "\\" FILENAME, DIGEST_HEX_8 },
	{ "sfv-min-line",           "_"      " "  DIGEST_HEX_8,      CHECK_FORMAT_SFV, HASH_FUNC_INVALID,      "_",      DIGEST_HEX_8 },

	//
	// CHECK_FORMAT_COMMENT
	//
	{ "empty-line",  "",          CHECK_FORMAT_COMMENT, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-comment", "# comment", CHECK_FORMAT_COMMENT, HASH_FUNC_INVALID, NULL, NULL },
	{ "sfv-comment", "; comment", CHECK_FORMAT_COMMENT, HASH_FUNC_INVALID, NULL, NULL },

	//
	// CHECK_FORMAT_INVALID
	//
	{ "plain-text",         "hello world",                               CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "invalid-utf8",       DIGEST_HEX_16 "  \xe9",                      CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "bsd-trailing-chars", "MD5 (" FILENAME ") = " DIGEST_HEX_32 "+++", CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "bsd-short-digest",   "MD5 (" FILENAME ") = " DIGEST_HEX_7,        CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "bsd-stdin-cksum",    "MD5 (-) = " DIGEST_HEX_32,                  CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "bsd-stdin-openssl",  "MD5(stdin)= " DIGEST_HEX_32,                CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "bsd-stdin-rhash",    "MD5   ((stdin)) = " DIGEST_HEX_32,          CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-short-digest",   DIGEST_HEX_7 "  " FILENAME,                  CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-stdin-cksum",    DIGEST_HEX_32 "  -",                         CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-stdin-openssl",  DIGEST_HEX_32 " *stdin",                     CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-stdin-rhash",    DIGEST_HEX_32 "  (stdin)",                   CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "gnu-esc-invalid",    "\\" DIGEST_HEX_64 "  " FILENAME "\\",       CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "sfv-trailing-chars", FILENAME " " DIGEST_HEX_8 "+++",             CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "sfv-short-digest",   FILENAME " " DIGEST_HEX_7,                   CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
	{ "sfv-long-digest",    FILENAME " " DIGEST_HEX_9,                   CHECK_FORMAT_INVALID, HASH_FUNC_INVALID, NULL, NULL },
};

static void test_check_parse_line(const void *data)
{
	const struct test_parse_data_s *t = data;

	enum hash_func_e id = HASH_FUNC_INVALID;
	char *filename = NULL;
	char *digest = NULL;

	const enum check_format_e format = check_line_parse(t->line, strlen(t->line),
		&id, &filename, &digest);

	g_assert_cmpint(format, ==, t->format);

	if (!CHECK_FORMAT_IS_VALID(t->format)) {
		g_assert_cmpint(id, ==, HASH_FUNC_INVALID);
		g_assert_null(filename);
		g_assert_null(digest);
		return;
	}

	g_assert_cmpint(id, ==, t->id);
	g_assert_cmpstr(filename, ==, t->filename);
	g_assert_cmpstr(digest, ==, t->digest);

	if (t->id != HASH_FUNC_INVALID)
		g_assert_cmpint(strlen(digest), ==, hash.funcs[t->id].digest_size * 2);

	g_free(filename);
	g_free(digest);
}

static const struct test_uri_data_s {
	const char *name;       // test name
	const char *check_uri;  // check file URI
	const char *filename;   // filename read from check file
	const char *target_uri; // expected target URI
} test_uri_data[] = {
	{ "native-absolute", "file:///not-tmp/test%20file.sha256",               "///tmp/test file.iso", "file:///tmp/test%20file.iso" },
	{ "native-relative", "file:///tmp/test%20file.sha256",                   "dir/test file.iso",    "file:///tmp/dir/test%20file.iso" },
	{ "remote-absolute", "sftp://user@host:2222/not-tmp/test%20file.sha256", "///tmp/test file.iso", "sftp://user@host:2222/tmp/test%20file.iso" },
	{ "remote-relative", "sftp://user@host:2222/tmp/test%20file.sha256",     "dir/test file.iso",    "sftp://user@host:2222/tmp/dir/test%20file.iso" },
};

static void test_check_file_add_uri(const void *data)
{
	const struct test_uri_data_s *t = data;

	GFile *file = g_file_new_for_uri(t->check_uri);
	GSList *ud_list = check_file_add_uri(NULL, file, t->filename, DIGEST_HEX_128);

	g_assert_nonnull(ud_list);

	const struct uri_digest_s *ud = ud_list->data;

	g_assert_cmpstr(ud->uri, ==, t->target_uri);
	g_assert_cmpstr(ud->digest, ==, DIGEST_HEX_128);

	uri_digest_list_free_full(ud_list);
	g_object_unref(file);
}

static const struct test_filetype_data_s {
	const char * const filename;
	const bool accept;
	const enum hash_func_e id;
} test_filetype_data[] = {
	// Accepted filenames
	{ ".sha256",          true, HASH_FUNC_SHA256 },
	{ "B2SUMS",           true, HASH_FUNC_BLAKE2B },
	{ "B3SUMS",           true, HASH_FUNC_BLAKE3 },
	{ "CHECKSUM.SHA256-", true, HASH_FUNC_SHA256 }, // https://download.freebsd.org/releases/ISO-IMAGES/15.1/CHECKSUM.SHA256-FreeBSD-15.1-RELEASE-amd64
	{ "CHECKSUM.SHA512-", true, HASH_FUNC_SHA512 }, // https://download.freebsd.org/releases/ISO-IMAGES/15.1/CHECKSUM.SHA512-FreeBSD-15.1-RELEASE-amd64
	{ "CHECKSUMS",        true, HASH_FUNC_INVALID },
	{ "MD5SUMS",          true, HASH_FUNC_MD5 },
	{ "SHA1.TXT",         true, HASH_FUNC_SHA1 },
	{ "SHA1SUMS",         true, HASH_FUNC_SHA1 },
	{ "SHA256SUMS",       true, HASH_FUNC_SHA256 }, // https://releases.ubuntu.com/26.04/SHA256SUMS
	{ "SHA512SUMS",       true, HASH_FUNC_SHA512 }, // https://cdimage.debian.org/debian-cd/current/amd64/iso-cd/SHA512SUMS
	{ "SHASUMS256.txt",   true, HASH_FUNC_SHA256 }, // https://nodejs.org/dist/latest/SHASUMS256.txt
	{ "b2sum.txt",        true, HASH_FUNC_BLAKE2B },
	{ "b2sums.txt",       true, HASH_FUNC_BLAKE2B }, // https://archlinux.org/iso/latest/b2sums.txt
	{ "b3sum.txt",        true, HASH_FUNC_BLAKE3 },
	{ "b3sums.txt",       true, HASH_FUNC_BLAKE3 },
	{ "md5.txt",          true, HASH_FUNC_MD5 },
	{ "md5sum.txt",       true, HASH_FUNC_MD5 },
	{ "md5sums",          true, HASH_FUNC_MD5 },
	{ "md5sums.txt",      true, HASH_FUNC_MD5 },
	{ "sha1.txt",         true, HASH_FUNC_SHA1 },
	{ "sha1sum.txt",      true, HASH_FUNC_SHA1 },
	{ "sha1sums.txt",     true, HASH_FUNC_SHA1 },
	{ "sha256.txt",       true, HASH_FUNC_SHA256 },
	{ "sha256sum.txt",    true, HASH_FUNC_SHA256 }, // https://mirrors.edge.kernel.org/linuxmint/stable/22.3/sha256sum.txt
	{ "sha256sums.txt",   true, HASH_FUNC_SHA256 }, // https://archlinux.org/iso/latest/sha256sums.txt
	{ "sha512.txt",       true, HASH_FUNC_SHA512 },
	{ "sha512sum.txt",    true, HASH_FUNC_SHA512 },
	{ "sha512sums.txt",   true, HASH_FUNC_SHA512 },
	{ "test.Md5",         true, HASH_FUNC_MD5 },
	{ "test.SFV",         true, HASH_FUNC_CRC32 },
	{ "test.SHA256",      true, HASH_FUNC_SHA256 },
	{ "test.md5",         true, HASH_FUNC_MD5 },
	{ "test.sfv",         true, HASH_FUNC_CRC32 },
	{ "test.sha1",        true, HASH_FUNC_SHA1 },
	{ "test.sha256",      true, HASH_FUNC_SHA256 },
	{ "test.sha256.txt",  true, HASH_FUNC_SHA256 },
	{ "test.sha256sum",   true, HASH_FUNC_SHA256 },
	// Accepted URIs
	{ "file:///test.sha256",          true, HASH_FUNC_SHA256 },
	{ "sftp://localhost/test.sha256", true, HASH_FUNC_SHA256 },
	// Rejected
	{ ".txt",                 false, HASH_FUNC_INVALID },
	{ "\xe9.md5",             false, HASH_FUNC_INVALID },
	{ "sftp://localhost.md5", false, HASH_FUNC_INVALID },
	{ "test",                 false, HASH_FUNC_INVALID },
	{ "test.txt",             false, HASH_FUNC_INVALID },
};

static void test_check_file_type_match(const void *data)
{
	const struct test_filetype_data_s *t = data;

	GFile *file = g_file_new_for_commandline_arg(t->filename);
	g_assert_nonnull(file);

	enum hash_func_e hint_id = HASH_FUNC_INVALID;
	const bool match = check_file_type_match(file, &hint_id);

	if (t->accept)
		g_assert_true(match);
	else
		g_assert_false(match);

	g_assert_cmpint(hint_id, ==, t->id);

	g_object_unref(file);
}

void test_check_add_tests(void)
{
	for (size_t i = 0; i < G_N_ELEMENTS(test_parse_data); i++) {
		char *path = g_strdup_printf("/check/parse/%s", test_parse_data[i].name);
		g_test_add_data_func(path, &test_parse_data[i], test_check_parse_line);
		g_free(path);
	}

	for (size_t i = 0; i < G_N_ELEMENTS(test_uri_data); i++) {
		char *path = g_strdup_printf("/check/uri/%s", test_uri_data[i].name);
		g_test_add_data_func(path, &test_uri_data[i], test_check_file_add_uri);
		g_free(path);
	}

	for (size_t i = 0; i < G_N_ELEMENTS(test_filetype_data); i++) {
		const char *filename = test_filetype_data[i].filename;
		const char *testname = g_utf8_validate(filename, -1, NULL) ? filename : "(invalid-utf8)";
		char *path = g_strdup_printf("/check/filetype/%s", testname);
		g_test_add_data_func(path, &test_filetype_data[i], test_check_file_type_match);
		g_free(path);
	}
}
