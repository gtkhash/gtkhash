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

#include <gio/gio.h>
#include <gmodule.h>
#include <gtk/gtk.h>
#include <libcaja-extension/caja-property-page.h>
#include <libcaja-extension/caja-property-page-provider.h>

#include "../common/module.h"
#include "../common/properties.h"
#include "../../hash/hash-file.h"

static GList *gtkhash_properties_get_pages(G_GNUC_UNUSED CajaPropertyPageProvider *provider,
	GList *files)
{
	// Only display page for a single file
	if (!files || files->next)
		return NULL;

	const GFileType file_type = caja_file_info_get_file_type(files->data);
	char *uri = caja_file_info_get_uri(files->data);

	char *mime_type = caja_file_info_get_mime_type(files->data);
	const bool supported = gtkhash_hash_file_type_is_supported(file_type, mime_type, uri);
	g_free(mime_type);

	if (!supported) {
		g_free(uri);
		return NULL;
	}

	struct page_s *page = gtkhash_properties_new_page(uri, 8);
	if (!page)
		return NULL;

	CajaPropertyPage *ppage = caja_property_page_new("GtkHash::properties",
		gtk_label_new(_("Checksums")), page->box);

	return g_list_append(NULL, ppage);
}

static void gtkhash_properties_pp_iface_init(CajaPropertyPageProviderIface *iface,
	G_GNUC_UNUSED void *data)
{
	iface->get_pages = gtkhash_properties_get_pages;
}

G_MODULE_EXPORT void caja_module_initialize(GTypeModule *module)
{
	gtkhash_module_register_type(module, CAJA_TYPE_PROPERTY_PAGE_PROVIDER,
		(GInterfaceInitFunc)gtkhash_properties_pp_iface_init, sizeof(GObject));
}

G_MODULE_EXPORT void caja_module_shutdown(void)
{
}

G_MODULE_EXPORT void caja_module_list_types(const GType **types, int *num_types)
{
	gtkhash_module_list_types(types, num_types);
}
