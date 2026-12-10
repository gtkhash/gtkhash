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

#undef G_DISABLE_ASSERT
#undef G_DISABLE_CAST_CHECKS

#include <stdlib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>

#include "test.h"
#include "callbacks.h"
#include "check.h"
#include "gui.h"
#include "hash.h"
#include "list.h"
#include "opts.h"
#include "hash/hash-func.h"

static void delay(void)
{
	for (int i = 0; i < 10; i++) {
		while (g_main_context_pending(NULL))
			g_main_context_iteration(NULL, false);
		g_usleep(g_test_slow() ? (G_USEC_PER_SEC / 250) : 1);
	}
}

static void trap_subprocess(void)
{
	g_assert_false(g_test_subprocess());
	g_test_trap_subprocess(NULL, 20 * G_USEC_PER_SEC, 0);
	g_test_trap_assert_passed();
}

static void select_gui_view(const enum gui_view_e view)
{
	gui_set_view(view);
	delay();
}

static void select_hash_func(const enum hash_func_e id, const bool active)
{
	if (hash.funcs[id].enabled == active)
		return;

	gtk_toggle_button_set_active(gui.hash_widgets[id].button, active);
	delay();

	g_assert_true(hash.funcs[id].enabled == active);
}

static void select_digest_format(const enum digest_format_e format)
{
	gui_set_digest_format(format);
	delay();

	g_assert_true(gui_get_digest_format() == format);
}

static void check_hash_func_digest(const enum hash_func_e id, const char *text,
	const char *hmac, const char *digest)
{
	gtk_entry_set_text(gui.entry_check_text, digest);
	gtk_entry_set_text(gui.entry_text, text);

	if (hmac) {
		gtk_toggle_button_set_active(gui.dialog_togglebutton_show_hmac, true);
		gtk_toggle_button_set_active(gui.togglebutton_hmac_text, true);
		gtk_entry_set_text(gui.entry_hmac_text, hmac);
	} else {
		gtk_toggle_button_set_active(gui.dialog_togglebutton_show_hmac, false);
		gtk_toggle_button_set_active(gui.togglebutton_hmac_text, false);
		gtk_entry_set_text(gui.entry_hmac_text, "");
	}

	delay();

	const char *output = gtk_entry_get_text(gui.hash_widgets[id].entry_text);
	g_assert_cmpstr(output, ==, digest);
}

static void test_hash_func(const struct hash_func_s *func)
{
	if (!func->supported) {
		g_test_skip("not supported");
		return;
	}

	bool tested = false;

#define t(FUNC, TEXT, DIGEST) \
	if (func->id == G_PASTE(HASH_FUNC_, FUNC)) { \
		select_hash_func(func->id, true); \
		check_hash_func_digest(func->id, TEXT, NULL, DIGEST); \
		tested = true; \
	}

	t(ADLER32,     "", "00000001");
	t(BLAKE2B,     "", "786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce");
	t(BLAKE2S,     "", "69217a3079908094e11121d042354a7c1f55b6482ca1a51e1b250dfd1ed0eef9");
	t(BLAKE2BP,    "", "b5ef811a8038f70b628fa8b294daae7492b1ebe343a80eaabbf1f6ae664dd67b9d90b0120791eab81dc96985f28849f6a305186a85501b405114bfa678df9380");
	t(BLAKE2SP,    "", "dd0e891776933f43c7d032b08a917e25741f8aa9a12c12e1cac8801500f2ca4f");
	t(BLAKE3,      "", "af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262");
	t(CRC32,       "", "00000000");
	t(GOST94,      "", "ce85b99cc46752fffee35cab9a7b0278abb4c2d2055cff685af4912c49490f8d");
	t(MD2,         "", "8350e5a3e24c153df2275c9f80692773");
	t(MD4,         "", "31d6cfe0d16ae931b73c59d7e0c089c0");
	t(MD5,         "", "d41d8cd98f00b204e9800998ecf8427e");
	t(RIPEMD160,   "", "9c1185a5c5e9fc54612808977ee8f548b2258d31");
	t(SHA1,        "", "da39a3ee5e6b4b0d3255bfef95601890afd80709");
	t(SHA224,      "", "d14a028c2a3a2bc9476102bb288234c415a2b01f828ea62ac5b3e42f");
	t(SHA256,      "", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	t(SHA384,      "", "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b");
	t(SHA512,      "", "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e");
	t(SHA3_224,    "", "6b4e03423667dbb73b6e15454f0eb1abd4597f9a1b078e3f5b5a6bc7");
	t(SHA3_256,    "", "a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a");
	t(SHA3_384,    "", "0c63a75b845e4f7d01107d852e4c2485c51a50aaaa94fc61995e71bbee983a2ac3713831264adb47fb6bd1e058d5f004");
	t(SHA3_512,    "", "a69f73cca23a9ac5c8b567dc185a756e97c982164fe25859e0d1dcc1475c80a615b2123af1f5f94c11e3e9402c3ac558f500199d95b6d3e301758586281dcd26");
	t(SM3,         "", "1ab21d8355cfa17f8e61194831e81a8f22bec8c728fefb747ed035eb5082aa2b");
	t(STREEBOG256, "", "3f539a213e97c802cc229d474c6aa32a825a360b2a933a949fd925208d9ce1bb");
	t(STREEBOG512, "", "8e945da209aa869f0455928529bcae4679e9873ab707b55315f56ceb98bef0a7362f715528356ee83cda5f2aac4c6ad2ba3a715c1bcd81cb8e9f90bf4c1c1a8a");
	t(TIGER,       "", "3293ac630c13f0245f92bbb1766e16167a4e58492dde73f3");
	t(WHIRLPOOL,   "", "19fa61d75522a4669b44e39c1d2e1726c530232130d407f89afee0964997f7a73e83be698b288febcf88e3e03c4f0757ea8964e59b63d93708b138cc42a66eb3");
	t(XXH32,       "", "02cc5d05");
	t(XXH64,       "", "ef46db3751d8e999");
	t(XXH3,        "", "2d06800538d394c2");
	t(XXH128,      "", "99aa06d3014798d86001c324468d497f");

	t(CRC32,       "The quick brown fox jumps over the lazy dog", "414fa339");
	t(BLAKE2B,     "The quick brown fox jumps over the lazy dog", "a8add4bdddfd93e4877d2746e62817b116364a1fa7bc148d95090bc7333b3673f82401cf7aa2e4cb1ecd90296e3f14cb5413f8ed77be73045b13914cdcd6a918");
	t(GOST94,      "The quick brown fox jumps over the lazy dog", "77b7fa410c9ac58a25f49bca7d0468c9296529315eaca76bd1a10f376d1f4294");
	t(MD2,         "The quick brown fox jumps over the lazy dog", "03d85a0d629d2c442e987525319fc471");
	t(MD4,         "The quick brown fox jumps over the lazy dog", "1bee69a46ba811185c194762abaeae90");
	t(MD5,         "The quick brown fox jumps over the lazy dog", "9e107d9d372bb6826bd81d3542a419d6");
	t(RIPEMD160,   "The quick brown fox jumps over the lazy dog", "37f332f68db77bd9d7edd4969571ad671cf9dd3b");
	t(SHA1,        "The quick brown fox jumps over the lazy dog", "2fd4e1c67a2d28fced849ee1bb76e7391b93eb12");
	t(SHA224,      "The quick brown fox jumps over the lazy dog", "730e109bd7a8a32b1cb9d9a09aa2325d2430587ddbc0c38bad911525");
	t(SHA256,      "The quick brown fox jumps over the lazy dog", "d7a8fbb307d7809469ca9abcb0082e4f8d5651e46d3cdb762d02d0bf37c9e592");
	t(SHA384,      "The quick brown fox jumps over the lazy dog", "ca737f1014a48f4c0b6dd43cb177b0afd9e5169367544c494011e3317dbf9a509cb1e5dc1e85a941bbee3d7f2afbc9b1");
	t(SHA512,      "The quick brown fox jumps over the lazy dog", "07e547d9586f6a73f73fbac0435ed76951218fb7d0c8d788a309d785436bbb642e93a252a954f23912547d1e8a3b5ed6e1bfd7097821233fa0538f3db854fee6");
	t(SHA3_224,    "The quick brown fox jumps over the lazy dog", "d15dadceaa4d5d7bb3b48f446421d542e08ad8887305e28d58335795");
	t(SHA3_256,    "The quick brown fox jumps over the lazy dog", "69070dda01975c8c120c3aada1b282394e7f032fa9cf32f4cb2259a0897dfc04");
	t(SHA3_384,    "The quick brown fox jumps over the lazy dog", "7063465e08a93bce31cd89d2e3ca8f602498696e253592ed26f07bf7e703cf328581e1471a7ba7ab119b1a9ebdf8be41");
	t(SHA3_512,    "The quick brown fox jumps over the lazy dog", "01dedd5de4ef14642445ba5f5b97c15e47b9ad931326e4b0727cd94cefc44fff23f07bf543139939b49128caf436dc1bdee54fcb24023a08d9403f9b4bf0d450");
	t(STREEBOG256, "The quick brown fox jumps over the lazy dog", "3e7dea7f2384b6c5a3d0e24aaa29c05e89ddd762145030ec22c71a6db8b2c1f4");
	t(STREEBOG512, "The quick brown fox jumps over the lazy dog", "d2b793a0bb6cb5904828b5b6dcfb443bb8f33efc06ad09368878ae4cdc8245b97e60802469bed1e7c21a64ff0b179a6a1e0bb74d92965450a0adab69162c00fe");
	t(TIGER,       "The quick brown fox jumps over the lazy dog", "6d12a41e72e644f017b6f0e2f7b44c6285f06dd5d2c5b075");
	t(WHIRLPOOL,   "The quick brown fox jumps over the lazy dog", "b97de512e91e3828b40d2b0fdce9ceb3c4a71f9bea8d88e75c4fa854df36725fd2b52eb6544edcacd6f8beddfea403cb55ae31f03ad62a5ef54e42ee82c3fb35");
	t(XXH32,       "The quick brown fox jumps over the lazy dog", "e85ea4de");
	t(XXH64,       "The quick brown fox jumps over the lazy dog", "0b242d361fda71bc");
	t(XXH3,        "The quick brown fox jumps over the lazy dog", "ce7d19a5418fb365");
	t(XXH128,      "The quick brown fox jumps over the lazy dog", "ddd650205ca3e7fa24a1cc2e3a8a7651");

	t(RIPEMD160, "message digest", "5d0689ef49d2fae572b881b123a85ffa21595f36");
	t(WHIRLPOOL, "message digest", "378c84a4126e2dc6e56dcc7458377aac838d00032230f53ce1f5700c0ffb4d3b8421557659ef55c106b4b52ac5a4aaa692ed920052838f3362e86dbd37a8903e");

	t(ADLER32,  "abc", "024d0127");
	t(BLAKE3,   "abc", "6437b3ac38465133ffb63b75273a8db548c558465d79db03fd359c6cd5bd9d85");
	t(CRC32,    "abc", "352441c2");
	t(SM3,      "abc", "66c7f0f462eeedd9d1f2d46bdc10e4e24167c4875cf2f7a2297da02b8f4ba8e0");
	t(TIGER,    "abc", "2aab1484e8c158f2bfb8c5ff41b57a525129131c957b5f93");
	t(XXH32,    "abc", "32d153ff");
	t(XXH64,    "abc", "44bc2cf5ad770999");
	t(XXH3,     "abc", "78af5f94892f3950");
	t(XXH128,   "abc", "06b05ab6733a618578af5f94892f3950");

	t(CRC32,  "123456789", "cbf43926");
	t(XXH32,  "123456789", "937bad67");
	t(XXH64,  "123456789", "8cb841db40e6ae83");
	t(XXH3,   "123456789", "72dcb18b67a17dff");
	t(XXH128, "123456789", "33119477ede5dcd5e9716427681d5860");

	t(SM3, "abcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcd", "debe9ff92275b8a138604889c18e5a4d6fdb70e5387e5765293dcba39c0c5732");

#undef t

	if (!tested)
		g_test_incomplete("not implemented");

	select_hash_func(func->id, false);
}

static void test_hash_func_hmac(const struct hash_func_s *func)
{
	if (!func->supported || !func->hmac_supported) {
		g_test_skip("not supported");
		return;
	}

	bool tested = false;

#define t(FUNC, TEXT, HMAC, DIGEST) \
	if (func->id == G_PASTE(HASH_FUNC_, FUNC)) { \
		select_hash_func(func->id, true); \
		check_hash_func_digest(func->id, TEXT, HMAC, DIGEST); \
		tested = true; \
	}

	// RFC 2202
	t(MD5,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"9294727a3638bb1c13f48ef8158bfc9d");
	t(MD5,
		"what do ya want for nothing?",
		"Jefe",
		"750c783e6ab0b503eaa86e310a5db738");
	t(SHA1,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"b617318655057264e28bc0b6fb378c8ef146be00");
	t(SHA1,
		"what do ya want for nothing?",
		"Jefe",
		"effcdf6ae5eb2fa2d27416d5f184df9c259a7c79");

	// RFC 2286
	t(RIPEMD160,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"24cb4bd67d20fc1a5d2ed7732dcc39377f0a5668");
	t(RIPEMD160,
		"what do ya want for nothing?",
		"Jefe",
		"dda6c0213a485a9e24f4742064a7f033b43c4069");

	// RFC 4231
	t(SHA224,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"896fb1128abbdf196832107cd49df33f47b4b1169912ba4f53684b22");
	t(SHA224,
		"what do ya want for nothing?",
		"Jefe",
		"a30e01098bc6dbbf45690f3a7e9e6d0f8bbea2a39e6148008fd05e44");
	t(SHA224,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"3a854166ac5d9f023f54d517d0b39dbd946770db9c2b95c9f6f565d1");
	t(SHA256,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
	t(SHA256,
		"what do ya want for nothing?",
		"Jefe",
		"5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
	t(SHA256,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2");
	t(SHA384,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"afd03944d84895626b0825f4ab46907f15f9dadbe4101ec682aa034c7cebc59cfaea9ea9076ede7f4af152e8b2fa9cb6");
	t(SHA384,
		"what do ya want for nothing?",
		"Jefe",
		"af45d2e376484031617f78d2b58a6b1b9c7ef464f5a01b47e42ec3736322445e8e2240ca5e69e2c78b3239ecfab21649");
	t(SHA384,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"6617178e941f020d351e2f254e8fd32c602420feb0b8fb9adccebb82461e99c5a678cc31e799176d3860e6110c46523e");
	t(SHA512,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cdedaa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854");
	t(SHA512,
		"what do ya want for nothing?",
		"Jefe",
		"164b7a7bfcf819e2e395fbe73b56e0a387bd64222e831fd610270cd7ea2505549758bf75c05a994a6d034f65f8f0e6fdcaeab1a34d4a6b4b636e070a38bce737");
	t(SHA512,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"e37b6a775dc87dbaa4dfa9f96e5e3ffddebd71f8867289865df5a32d20cdc944b6022cac3c4982b10d5eeb55c3e4de15134676fb6de0446065c97440fa8c6a58");

	// http://wolfgang-ehrhardt.de/hmac-sha3-testvectors.html
	t(SHA3_224,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"3b16546bbc7be2706a031dcafd56373d9884367641d8c59af3c860f7");
	t(SHA3_224,
		"what do ya want for nothing?",
		"Jefe",
		"7fdb8dd88bd2f60d1b798634ad386811c2cfc85bfaf5d52bbace5e66");
	t(SHA3_256,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"ba85192310dffa96e2a3a40e69774351140bb7185e1202cdcc917589f95e16bb");
	t(SHA3_256,
		"what do ya want for nothing?",
		"Jefe",
		"c7d4072e788877ae3596bbb0da73b887c9171f93095b294ae857fbe2645e1ba5");
	t(SHA3_384,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"68d2dcf7fd4ddd0a2240c8a437305f61fb7334cfb5d0226e1bc27dc10a2e723a20d370b47743130e26ac7e3d532886bd");
	t(SHA3_384,
		"what do ya want for nothing?",
		"Jefe",
		"f1101f8cbf9766fd6764d2ed61903f21ca9b18f57cf3e1a23ca13508a93243ce48c045dc007f26a21b3f5e0e9df4c20a");
	t(SHA3_512,
		"Hi There",
		"\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b\x0b",
		"eb3fbd4b2eaab8f5c504bd3a41465aacec15770a7cabac531e482f860b5ec7ba47ccb2c6f2afce8f88d22b6dc61380f23a668fd3888bb80537c0a0b86407689e");
	t(SHA3_512,
		"what do ya want for nothing?",
		"Jefe",
		"5a4bfeab6166427c7a3647b747292b8384537cdb89afb3bf5665e4c5e709350b287baec921fd7ca0ee7a0c31d022a95e1fc92ba9d77df883960275beb4e62024");

	// https://docs.python.org/3/library/hashlib.html
	t(BLAKE2S,
		"message",
		"secret key",
		"e3c8102868d28b5ff85fc35dda07329970d1a01e273c37481326fe0c861c8142");
	t(BLAKE2S,
		"",
		"",
		"eaf4bb25938f4d20e72656bbbc7a9bf63c0c18537333c35bdb67db1402661acd");
	t(BLAKE2S,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"cb60f6a791f140bf8aa2e51ff358cdb2cc5c0333045b7fb77aba7ab3b0cfb237");
	t(BLAKE2B,
		"",
		"",
		"198cd2006f66ff83fbbd913f78aca2251caf4f19fe9475aade8cf2091b99a68466775177424f58286886cbae8229644cec747237d4b721735485e17372fdf59c");
	t(BLAKE2B,
		"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.",
		"\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa",
		"ab347980a64b5e825dd10e7d32fd43a01a8e6dea267ab9ad7d913524526618925311afbcb0c49519cbebdd709540a8d725fb911ac2aee9b2a3aa43d796123393");

#undef t

	if (!tested)
		g_test_incomplete("not implemented");

	select_hash_func(func->id, false);
}

static void test_opt_help(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		g_shell_parse_argv("t --help", &argc, &argv, NULL);

		opts_preinit(argv);
		exit(EXIT_FAILURE);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("*--help*");
	g_test_trap_assert_stdout("*--version*");
}

static void test_opt_version(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		g_shell_parse_argv("t --version", &argc, &argv, NULL);

		opts_preinit(argv);
		exit(EXIT_FAILURE);
	}

	trap_subprocess();
	g_test_trap_assert_stdout(PACKAGE_STRING "*");
}

static void test_opt_check_text(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		g_shell_parse_argv("t -c fail -t aa --check 0123abcdef", &argc, &argv, NULL);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		puts(gtk_entry_get_text(gui.entry_check_text));
		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("0123abcdef*");
}

G_NORETURN static gboolean exit_success(G_GNUC_UNUSED void *data)
{
	exit(EXIT_SUCCESS);
}

static void test_opt_check_file(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		char *args = g_strdup_printf("t --check-file '%s'",
			g_test_get_filename(G_TEST_BUILT, "test.md5sum", NULL));

		g_shell_parse_argv(args, &argc, &argv, NULL);
		g_free(args);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		g_assert_true(hash.funcs[HASH_FUNC_MD5].supported);
		g_assert_true(hash.funcs[HASH_FUNC_MD5].enabled);
		g_assert_true(gui.view == GUI_VIEW_FILE_LIST);
		g_assert_cmpint(list_get_store_rows(), ==, 10);

		g_timeout_add_seconds(1, exit_success, NULL);

		for (;;)
			g_main_context_iteration(NULL, true);

		exit(EXIT_FAILURE);
	}

	trap_subprocess();
}

static void test_opt_function_enable(void)
{
	if (g_test_subprocess()) {
		enum hash_func_e id = HASH_FUNC_INVALID;

		// Select first available function for the test
		for (int i = 0; i < HASH_FUNCS_N; i++) {
			if (hash.funcs[i].supported) {
				id = i;
				break;
			}
		}

		if (id == HASH_FUNC_INVALID)
			exit(EXIT_FAILURE);

		// Disable the function
		gtk_toggle_button_set_active(gui.hash_widgets[id].button, false);
		delay();

		if (hash.funcs[id].enabled)
			exit(EXIT_FAILURE);

		// Enable the function from cmdline
		char *str = g_strdup_printf("%s %s", "t --function XX -f", hash.funcs[id].name);
		int argc;
		char **argv;
		g_shell_parse_argv(str, &argc, &argv, NULL);
		g_free(str);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		if (hash.funcs[id].enabled)
			exit(EXIT_SUCCESS);
		else
			exit(EXIT_FAILURE);
	}

	trap_subprocess();
	g_test_trap_assert_stderr("*Unknown*XX*");
}

static void test_opt_function_disable(void)
{
	if (g_test_subprocess()) {
		GString *args = g_string_new("t");

		// Enable all functions
		for (int i = 0; i < HASH_FUNCS_N; i++) {
			if (hash.funcs[i].supported) {
				gtk_toggle_button_set_active(gui.hash_widgets[i].button, true);
				delay();
				// Append cmdline arg to disable the function
				g_string_append_printf(args, " -f +%s -f -%s",
					hash.funcs[i].name, hash.funcs[i].name);
			}
		}

		if (!gtkhash_hash_func_count_enabled(hash.funcs))
			exit(EXIT_FAILURE);

		g_string_append_printf(args, " -- '%s'",
			g_test_get_filename(G_TEST_BUILT, "10M.bytes", NULL));

		int argc;
		char **argv;

		g_shell_parse_argv(args->str, &argc, &argv, NULL);
		g_string_free(args, true); // g_string_free_deep()

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		if (!gtkhash_hash_func_count_enabled(hash.funcs))
			exit(EXIT_SUCCESS);
		else
			exit(EXIT_FAILURE);
	}

	trap_subprocess();
}

static void test_content_width(void)
{
	int width = -1;
	gtk_widget_get_preferred_width(gtk_bin_get_child(GTK_BIN(gui.window)), &width, NULL);
	g_assert_cmpint(width, >, 0);
	g_assert_cmpint(width, <, 720); // metainfo required display_length
}

static void test_opt_file(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		char *args = g_strdup_printf("t -- '%s'",
			g_test_get_filename(G_TEST_BUILT, "10M.bytes", NULL));

		g_shell_parse_argv(args, &argc, &argv, NULL);
		g_free(args);

		select_hash_func(HASH_FUNC_MD5, true);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		g_assert_true(gui.view == GUI_VIEW_FILE);

		// Started from cmdline
		while (!*gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file))
			g_main_context_iteration(NULL, true);
		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file));

		// Started from Hash button
		gtk_button_clicked(gui.button_hash);
		delay();
		while (!*gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file))
			g_main_context_iteration(NULL, true);
		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file));

		// Started from function label
		gtk_button_clicked(GTK_BUTTON(gui.hash_widgets[HASH_FUNC_MD5].label_file));
		delay();
		while (!*gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file))
			g_main_context_iteration(NULL, true);
		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file));

		test_content_width();

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout(
		"*f1c9645dbc14efddc7d8a322685f26eb*"
		"*f1c9645dbc14efddc7d8a322685f26eb*"
		"*f1c9645dbc14efddc7d8a322685f26eb*");
}

static void test_opt_file_list(void)
{
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		char *args = g_strdup_printf("t -- '%s' '%s'",
			g_test_get_filename(G_TEST_BUILT, "0.bytes", NULL),
			g_test_get_filename(G_TEST_BUILT, "0.bytes", NULL));

		g_shell_parse_argv(args, &argc, &argv, NULL);
		g_free(args);

		select_hash_func(HASH_FUNC_MD5, true);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		g_assert_true(gui.view == GUI_VIEW_FILE_LIST);
		g_assert_cmpint(list_get_store_rows(), ==, 2);

		GtkTreeIter store_iter;
		gtk_tree_model_iter_nth_child(GTK_TREE_MODEL(gui.liststore), &store_iter, NULL, 1);

		char *digest;
		while (!(digest = list_get_digest(&store_iter, HASH_FUNC_MD5)))
			g_main_context_iteration(NULL, true);
		puts(digest);
		g_free(digest);

		gtk_tree_selection_select_all(gui.treeselection);
		delay();
		list_remove_selection();
		delay();
		g_assert_cmpint(list_get_store_rows(), ==, 0);

		test_content_width();

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("*d41d8cd98f00b204e9800998ecf8427e*");
}

static void test_digest_format_hex_lower(void)
{
	if (g_test_subprocess()) {
		select_gui_view(GUI_VIEW_TEXT);
		select_hash_func(HASH_FUNC_MD5, true);
		select_digest_format(DIGEST_FORMAT_HEX_LOWER);

		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_text));

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("*d41d8cd98f00b204e9800998ecf8427e*");
}

static void test_digest_format_hex_upper(void)
{
	if (g_test_subprocess()) {
		select_gui_view(GUI_VIEW_TEXT);
		select_hash_func(HASH_FUNC_MD5, true);
		select_digest_format(DIGEST_FORMAT_HEX_UPPER);

		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_text));

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("*D41D8CD98F00B204E9800998ECF8427E*");
}

static void test_digest_format_base64(void)
{
	if (g_test_subprocess()) {
		select_gui_view(GUI_VIEW_TEXT);
		select_hash_func(HASH_FUNC_MD5, true);
		select_digest_format(DIGEST_FORMAT_BASE64);

		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_text));

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
	g_test_trap_assert_stdout("*1B2M2Y8AsgTpgAmY7PhCfg==*");
}

static void check_hash_file_md5(const char *uri, const char *hmac, const char *digest)
{
	if (!g_file_test(uri, G_FILE_TEST_EXISTS)) {
		g_test_skip("missing");
		return;
	}

	if (g_test_subprocess()) {
		int argc;
		char **argv;
		char *args = g_strdup_printf("t -- %s", uri);

		g_shell_parse_argv(args, &argc, &argv, NULL);
		g_free(args);

		select_hash_func(HASH_FUNC_MD5, true);

		if (hmac) {
			select_gui_view(GUI_VIEW_FILE);
			gtk_toggle_button_set_active(gui.dialog_togglebutton_show_hmac, true);
			gtk_toggle_button_set_active(gui.togglebutton_hmac_file, true);
			gtk_entry_set_text(gui.entry_hmac_file, hmac);
			delay();
		}

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		g_assert_true(gui.view == GUI_VIEW_FILE);

		while (!*gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file))
			g_main_context_iteration(NULL, true);
		puts(gtk_entry_get_text(gui.hash_widgets[HASH_FUNC_MD5].entry_file));

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();

	char *pattern = g_strdup_printf("*%s*", digest);
	g_test_trap_assert_stdout(pattern);
	g_free(pattern);
}

static void test_hash_dev_blk_empty(void)
{
	const char *dev = g_getenv("GTKHASH_TEST_BLKDEV_EMPTY");

	if (!dev || !*dev) {
		g_test_skip("missing");
		return;
	}

	check_hash_file_md5(dev, NULL, "d41d8cd98f00b204e9800998ecf8427e"); // 0.bytes
}

static void test_hash_dev_blk_data(void)
{
	const char *dev = g_getenv("GTKHASH_TEST_BLKDEV_DATA");

	if (!dev || !*dev) {
		g_test_skip("missing");
		return;
	}

	check_hash_file_md5(dev, NULL, "f1c9645dbc14efddc7d8a322685f26eb"); // 10M.bytes
}

static void test_hash_dev_chr_null(void)
{
	check_hash_file_md5("/dev/null", NULL, "d41d8cd98f00b204e9800998ecf8427e");
}

static void test_hash_dev_chr_zero(void)
{
	if (!g_file_test("/dev/zero", G_FILE_TEST_EXISTS)) {
		g_test_skip("missing");
		return;
	}

	// Hash /dev/zero until cancelled
	if (g_test_subprocess()) {
		int argc;
		char **argv;
		g_shell_parse_argv("t -- /dev/zero", &argc, &argv, NULL);

		select_hash_func(HASH_FUNC_MD5, true);

		opts_preinit(argv);
		g_strfreev(argv);

		opts_postinit();
		delay();

		g_assert_true(gui.view == GUI_VIEW_FILE);

		// Wait for some hashing progress
		while (g_strcmp0(gtk_progress_bar_get_text(gui.progressbar), " ") == 0)
			g_main_context_iteration(NULL, true);

		// Cancel hashing
		gtk_button_clicked(gui.button_stop);
		while (gtk_widget_get_sensitive(GTK_WIDGET(gui.button_stop)))
			g_main_context_iteration(NULL, true);

		// No digest
		g_assert_true(gtk_entry_get_text_length(gui.hash_widgets[HASH_FUNC_MD5].entry_file) == 0);

		exit(EXIT_SUCCESS);
	}

	trap_subprocess();
}

static void check_hash_file_md5_inaccurate_size(const char *filename)
{
	GStatBuf statbuf;
	if (g_stat(filename, &statbuf) != 0) {
		g_test_skip("missing");
		return;
	}

	char *contents = NULL;
	gsize len = 0;
	if (!g_file_get_contents(filename, &contents, &len, NULL)) {
		g_test_skip("unreadable");
		return;
	}

	// Confirming inaccurate file size
	g_assert_cmpint(statbuf.st_size, !=, len);

	GChecksum *checksum = g_checksum_new(G_CHECKSUM_MD5);
	g_checksum_update(checksum, (const uint8_t *)contents, len);

	check_hash_file_md5(filename, NULL, g_checksum_get_string(checksum));

	g_free(contents);
	g_checksum_free(checksum);
}

static void test_hash_file_proc(void)
{
	check_hash_file_md5_inaccurate_size("/proc/version");
}

static void test_hash_file_sys(void)
{
	check_hash_file_md5_inaccurate_size("/sys/kernel/vmcoreinfo");
}

static void check_hash_file_md5_hmac(const size_t key_size, const char *digest)
{
	char *key = g_malloc0(key_size + 1);
	memset(key, 'a', key_size);

	g_assert_cmpuint(strlen(key), ==, key_size);

	const char *filename = g_test_get_filename(G_TEST_BUILT, "1.bytes", NULL);
	check_hash_file_md5(filename, key, digest);

	g_free(key);
}

static void test_hash_file_hmac_key_zero(void)
{
	check_hash_file_md5_hmac(0, "069ae042daa1893db55db3d88e52fd39");
}

static void test_hash_file_hmac_key_lt_block(void)
{
	const size_t key_size = hash.funcs[HASH_FUNC_MD5].block_size - 1;
	g_assert_cmpuint(key_size, <, hash.funcs[HASH_FUNC_MD5].block_size);
	check_hash_file_md5_hmac(key_size, "32984c072fe4506427517ab703ea1ad9");
}

static void test_hash_file_hmac_key_eq_block(void)
{
	const size_t key_size = hash.funcs[HASH_FUNC_MD5].block_size;
	g_assert_cmpuint(key_size, ==, hash.funcs[HASH_FUNC_MD5].block_size);
	check_hash_file_md5_hmac(key_size, "b30ae7eb7c8f2c6dbe84b209cbb8cc63");
}

static void test_hash_file_hmac_key_gt_block(void)
{
	const size_t key_size = hash.funcs[HASH_FUNC_MD5].block_size + 1;
	g_assert_cmpuint(key_size, >, hash.funcs[HASH_FUNC_MD5].block_size);
	check_hash_file_md5_hmac(key_size, "2e9f15852229ffbc9fbe85661bab39e0");
}

static void add_tests(void)
{
	select_gui_view(GUI_VIEW_TEXT);

	const char * const lib = g_getenv("GTKHASH_TEST_LIB");

	// Test plain hash
	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (lib && !hash.funcs[i].supported)
			continue;

		char *path = g_strdup_printf("/hash/lib/%s/%s", lib ? lib : "any",
			hash.funcs[i].name);
		g_test_add_data_func(path, &hash.funcs[i],
			(GTestDataFunc)test_hash_func);
		g_free(path);
	}

	// Test HMAC
	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (lib && (!hash.funcs[i].supported || !hash.funcs[i].hmac_supported))
			continue;

		char *path = g_strdup_printf("/hash/lib/%s/HMAC-%s", lib ? lib : "any",
			hash.funcs[i].name);
		g_test_add_data_func(path, &hash.funcs[i],
			(GTestDataFunc)test_hash_func_hmac);
		g_free(path);
	}

	if (lib)
		return;

	// Test cmdline options
	g_test_add_func("/opt/help", test_opt_help);
	g_test_add_func("/opt/version", test_opt_version);
	g_test_add_func("/opt/check/text", test_opt_check_text);
	g_test_add_func("/opt/check/file", test_opt_check_file);
	g_test_add_func("/opt/function/enable", test_opt_function_enable);
	g_test_add_func("/opt/function/disable", test_opt_function_disable);
	g_test_add_func("/opt/file", test_opt_file);
	g_test_add_func("/opt/file-list", test_opt_file_list);

	// Test digest formats
	g_test_add_func("/digest-format/base64", test_digest_format_base64);
	g_test_add_func("/digest-format/hex-lower", test_digest_format_hex_lower);
	g_test_add_func("/digest-format/hex-upper", test_digest_format_hex_upper);

	// Test hashing block devices
	g_test_add_func("/hash/dev/blk/empty", test_hash_dev_blk_empty);
	g_test_add_func("/hash/dev/blk/data", test_hash_dev_blk_data);

	// Test hashing character devices
	g_test_add_func("/hash/dev/chr/null", test_hash_dev_chr_null);
	g_test_add_func("/hash/dev/chr/zero", test_hash_dev_chr_zero);

	// Test hashing files with inaccurate file sizes
	g_test_add_func("/hash/file/proc", test_hash_file_proc);
	g_test_add_func("/hash/file/sys", test_hash_file_sys);

	// Test hashing files with HMAC enabled
	g_test_add_func("/hash/file/hmac/key-zero", test_hash_file_hmac_key_zero);
	g_test_add_func("/hash/file/hmac/key-lt-block", test_hash_file_hmac_key_lt_block);
	g_test_add_func("/hash/file/hmac/key-eq-block", test_hash_file_hmac_key_eq_block);
	g_test_add_func("/hash/file/hmac/key-gt-block", test_hash_file_hmac_key_gt_block);

	// Test checksum file parsing
	test_check_add_tests();
}

int main(int argc, char **argv)
{
	gtk_test_init(&argc, &argv);

	// GTK3 leaks memory when animations are enabled
	g_object_set(gtk_settings_get_default(), "gtk-enable-animations", false, NULL);

	hash_init();
	gui_init();
	check_init();

	// Ignore user input during testing
	gtk_widget_set_sensitive(GTK_WIDGET(gui.window), false);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.dialog), false);

	gtk_widget_show_now(GTK_WIDGET(gui.window));
	gtk_widget_show_now(GTK_WIDGET(gui.dialog));

	callbacks_init();
	add_tests();

	if (!g_test_subprocess())
		g_test_set_nonfatal_assertions();

	const int status = g_test_run();

	check_deinit();
	gui_deinit();
	hash_deinit();

	return status;
}
