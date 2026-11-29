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
#include <stdio.h>
#include <stdbool.h>
#include <glib/gi18n.h>
#include <gtk/gtk.h>

#include "opts.h"
#include "hash.h"
#include "gui.h"
#include "list.h"
#include "prefs.h"
#include "check.h"
#include "uri-digest.h"

static struct {
	char *check;
	char **check_files;
	char *text;
	char **funcs;
	char **files;
	gboolean no_detect;
	gboolean version;
} opts = {
	.check = NULL,
	.check_files = NULL,
	.text = NULL,
	.funcs = NULL,
	.files = NULL,
	.no_detect = false,
	.version = false,
};

static void opts_free(void)
{
	g_clear_pointer(&opts.check, g_free);
	g_clear_pointer(&opts.check_files, g_strfreev);
	g_clear_pointer(&opts.text, g_free);
	g_clear_pointer(&opts.funcs, g_strfreev);
	g_clear_pointer(&opts.files, g_strfreev);
}

void opts_preinit(char **argv)
{
	GOptionEntry entries[] = {
		{
			"check", 'c', 0, G_OPTION_ARG_STRING, &opts.check,
			C_(PACKAGE " --help", "Check against the specified digest or checksum"),
			C_(PACKAGE " --help", "DIGEST")
		},
		{
			"check-file", 'C', 0, G_OPTION_ARG_STRING_ARRAY, &opts.check_files,
			C_(PACKAGE " --help", "Read and verify checksums from the specified file"),
			C_(PACKAGE " --help", "FILE|URI")
		},
		{
			"no-detect", 'n', 0, G_OPTION_ARG_NONE, &opts.no_detect,
			C_(PACKAGE " --help", "Do not automatically detect checksum files"), NULL
		},
		{
			"function", 'f', 0, G_OPTION_ARG_STRING_ARRAY, &opts.funcs,
			C_(PACKAGE " --help", "Enable or disable the specified hash function"),
			C_(PACKAGE " --help", "[+-]FUNCTION")
		},
		{
			"text", 't', 0, G_OPTION_ARG_STRING, &opts.text,
			C_(PACKAGE " --help", "Hash the specified text"),
			C_(PACKAGE " --help", "TEXT")
		},
		{
			"version", 'v', 0, G_OPTION_ARG_NONE, &opts.version,
			C_(PACKAGE " --help", "Show version information"), NULL
		},
		{
			G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_FILENAME_ARRAY, &opts.files,
			NULL, C_(PACKAGE " --help", "[FILE|URI...]")
		},
		{ NULL, 0, 0, 0, NULL, NULL, NULL }
	};

	GOptionContext *context = g_option_context_new(NULL);
	GError *error = NULL;

	g_option_context_add_main_entries(context, entries, GETTEXT_PACKAGE);
	g_option_context_add_group(context, gtk_get_option_group(false));

	char **strv = g_strdupv(argv);
	g_option_context_parse_strv(context, &strv, &error);
	g_option_context_free(context);
	g_strfreev(strv);

	if (error) {
		g_warning("%s", error->message);
		g_clear_error(&error);
		opts_free();
		exit(EXIT_FAILURE);
	}

	if (opts.version) {
		const char *snap_version = NULL;
		if (g_strcmp0(g_getenv("SNAP_NAME"), PACKAGE) == 0)
			snap_version = g_getenv("SNAP_VERSION");
		printf("%s %s\n", PACKAGE_NAME, snap_version ? snap_version : VERSION);

		opts_free();
		exit(EXIT_SUCCESS);
	}
}

void opts_postinit(void)
{
	if (opts.funcs)
		hash_funcs_enable_strv((const char **)opts.funcs);

	if (opts.check && *opts.check)
		gui_add_check(opts.check);

	GSList *ud_list = NULL;
	GPtrArray *messages = g_ptr_array_new_with_free_func(g_free);

	if (opts.check_files) {
		for (int i = 0; opts.check_files[i]; i++) {
			GFile *file = g_file_new_for_commandline_arg(opts.check_files[i]);
			enum hash_func_e hint_id = HASH_FUNC_INVALID;
			check_file_type_match(file, &hint_id);
			ud_list = check_file_load(ud_list, file, hint_id, messages);
			g_object_unref(file);
		}
	}

	if (opts.files) {
		for (int i = 0; opts.files[i]; i++) {
			GFile *file = g_file_new_for_commandline_arg(opts.files[i]);
			enum hash_func_e hint_id = HASH_FUNC_INVALID;
			if (!opts.no_detect && check_file_type_match(file, &hint_id))
				ud_list = check_file_load(ud_list, file, hint_id, messages);
			else
				ud_list = g_slist_prepend(ud_list, uri_digest_new(g_file_get_uri(file), NULL));
			g_object_unref(file);
		}
	}

	ud_list = g_slist_reverse(ud_list);
	const unsigned int added_n = gui_add_ud_list(ud_list, GUI_VIEW_INVALID, messages);

	g_ptr_array_free(messages, true);
	uri_digest_list_free_full(ud_list);

	if (added_n > 0) {
		gui_update();
		gui_start_hash();
	} else if (opts.text) {
		gui_add_text(opts.text);
	} else if (GUI_VIEW_IS_VALID(gui.view)) {
		// view was loaded from prefs
		gui_update();
	}

	opts_free();
}
