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

#include <stdbool.h>
#include <gtk/gtk.h>

#include "properties.h"
#include "properties-hash.h"
#include "properties-list.h"
#include "../../hash/hash-file.h"
#include "../../hash/digest-format.h"
#include "../../util/util.h"

void gtkhash_hash_file_report_cb(void *data, const goffset file_size, const goffset total_read,
	GTimer *timer)
{
	struct page_s *page = data;

	gtk_progress_bar_set_fraction(page->progressbar, (double)total_read / (double)file_size);

	const double elapsed = g_timer_elapsed(timer, NULL);

	char *text = gtkhash_format_progress(file_size, total_read, elapsed);
	if (text) {
		gtk_progress_bar_set_text(page->progressbar, text);
		g_free(text);
	}
}

void gtkhash_hash_file_report_unknown_cb(void *data, const goffset total_read, GTimer *timer)
{
	struct page_s *page = data;

	gtk_progress_bar_pulse(page->progressbar);

	const double elapsed = g_timer_elapsed(timer, NULL);

	char *text = gtkhash_format_progress_unknown(total_read, elapsed);
	if (text) {
		gtk_progress_bar_set_text(page->progressbar, text);
		g_free(text);
	}
}

void gtkhash_hash_file_finish_cb(void *data, const char * const *digests)
{
	for (int i = 0; i < HASH_FUNCS_N; i++)
		if (digests[i])
			gtkhash_properties_list_set_digest(data, i, digests[i]);

	// Reset enabled state following single-function hash
	gtkhash_properties_list_reset_enabled(data);

	gtkhash_properties_idle(data);
}

void gtkhash_hash_file_error_cb(void *data, const GError * const error)
{
	struct page_s *page = data;

	gtkhash_hash_file_stop_cb(data);

	gtk_progress_bar_set_fraction(page->progressbar, 0.0);
	gtk_progress_bar_set_text(page->progressbar, error->message);
	gtk_widget_set_visible(GTK_WIDGET(page->progressbar), true);
}

void gtkhash_hash_file_stop_cb(void *data)
{
	// Reset enabled state following single-function hash
	gtkhash_properties_list_reset_enabled(data);

	gtkhash_properties_idle((struct page_s *)data);
}

void gtkhash_properties_hash_start(struct page_s *page, struct hash_func_s *func,
	const uint8_t *hmac_key, const size_t key_size)
{
	// Single-function hash
	if (func) {
		for (int i = 0; i < HASH_FUNCS_N; i++) {
			if (!page->funcs[i].supported || i == func->id)
				continue;
			page->funcs[i].enabled = false;
		}
	}

	gtkhash_hash_file(page->hfile, page->uri, DIGEST_FORMAT_HEX_LOWER, hmac_key, key_size, page);
}

void gtkhash_properties_hash_stop(struct page_s *page)
{
	gtkhash_hash_file_cancel(page->hfile);
}

void gtkhash_properties_hash_init(struct page_s *page)
{
	gtkhash_hash_func_init_all(page->funcs);
	page->hfile = gtkhash_hash_file_new(page->funcs);
}

void gtkhash_properties_hash_deinit(struct page_s *page)
{
	g_clear_pointer(&page->hfile, gtkhash_hash_file_free);
	gtkhash_hash_func_deinit_all(page->funcs);
}
