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
#include <string.h>
#include <errno.h>
#include <glib/gi18n.h>
#include <gio/gio.h>
#include <gtk/gtk.h>

#include "gui.h"
#include "callbacks.h"
#include "check.h"
#include "hash.h"
#include "list.h"
#include "prefs.h"
#include "uri-digest.h"
#include "hash/digest-format.h"
#include "hash/hash-file.h"
#include "hash/hash-func.h"
#include "util/util.h"

#define GUI_RESOURCE_INFOBAR "/org/gtkhash/gtkhash/infobar.ui"
#define GUI_RESOURCE_PREFS "/org/gtkhash/gtkhash/prefs.ui"
#define GUI_RESOURCE_WINDOW "/org/gtkhash/gtkhash/window.ui"

#define GUI_MESSAGES_MAX 5

struct gui_s gui = {
	.view = GUI_VIEW_INVALID,
	.state = GUI_STATE_INVALID,
};

static GObject *gui_get_object(GtkBuilder *builder, const char *name)
{
	g_assert(name);

	GObject *obj = gtk_builder_get_object(builder, name);
	if (!obj)
		g_error("unknown object: \"%s\"", name);

	return obj;
}

static void gui_init_objects(GtkBuilder *builder)
{
	// Window
	gui.window = GTK_APPLICATION_WINDOW(gui_get_object(builder,
		"window"));

	// Header Bar
	gui.box_buttons = GTK_BOX(gui_get_object(builder,
		"box_buttons"));
	gui.menubutton = GTK_MENU_BUTTON(gui_get_object(builder,
		"menubutton"));
	gui.togglebutton_view_file = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_view_file"));
	gui.togglebutton_view_file_list = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_view_file_list"));
	gui.togglebutton_view_text = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_view_text"));

	// Messages
	gui.box_messages = GTK_BOX(gui_get_object(builder,
		"box_messages"));

	// Containers
	gui.vbox_single = GTK_BOX(gui_get_object(builder,
		"vbox_single"));
	gui.vbox_list = GTK_BOX(gui_get_object(builder,
		"vbox_list"));
	gui.hbox_output = GTK_BOX(gui_get_object(builder,
		"hbox_output"));
	gui.vbox_outputlabels = GTK_BOX(gui_get_object(builder,
		"vbox_outputlabels"));
	gui.vbox_digests_file = GTK_BOX(gui_get_object(builder,
		"vbox_digests_file"));
	gui.vbox_digests_text = GTK_BOX(gui_get_object(builder,
		"vbox_digests_text"));

	// Inputs
	gui.chooser.button = GTK_BUTTON(gui_get_object(builder,
		"button_chooser"));
	gui.chooser.image = GTK_IMAGE(gui_get_object(builder,
		"image_chooser"));
	gui.chooser.label = GTK_LABEL(gui_get_object(builder,
		"label_chooser"));
	gui.entry_text = GTK_ENTRY(gui_get_object(builder,
		"entry_text"));
	gui.entry_check_file = GTK_ENTRY(gui_get_object(builder,
		"entry_check_file"));
	gui.entry_check_text = GTK_ENTRY(gui_get_object(builder,
		"entry_check_text"));
	gui.togglebutton_hmac_file = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_hmac_file"));
	gui.togglebutton_hmac_text = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_hmac_text"));
	gui.entry_hmac_file = GTK_ENTRY(gui_get_object(builder,
		"entry_hmac_file"));
	gui.entry_hmac_text = GTK_ENTRY(gui_get_object(builder,
		"entry_hmac_text"));

	// Labels
	gui.label_file = GTK_LABEL(gui_get_object(builder,
		"label_file"));
	gui.label_text = GTK_LABEL(gui_get_object(builder,
		"label_text"));

	// Tree View
	gui.treeview = GTK_TREE_VIEW(gui_get_object(builder,
		"treeview"));
	gui.treeselection = GTK_TREE_SELECTION(gui_get_object(builder,
		"treeselection"));
	gui.menu_treeview = GTK_MENU(gui_get_object(builder,
		"menu_treeview"));
	g_object_ref(gui.menu_treeview);
	gui.menu_treeview_copy = GTK_MENU(gui_get_object(builder,
		"menu_treeview_copy"));
	gui.menuitem_treeview_copy = GTK_MENU_ITEM(gui_get_object(builder,
		"menuitem_treeview_copy"));
	gui.togglebutton_filter_all = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_filter_all"));
	gui.togglebutton_filter_pending = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_filter_pending"));
	gui.togglebutton_filter_match = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_filter_match"));
	gui.togglebutton_filter_mismatch = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_filter_mismatch"));
	gui.togglebutton_filter_error = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_filter_error"));
	gui.togglebutton_search = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"togglebutton_search"));
	gui.searchentry = GTK_SEARCH_ENTRY(gui_get_object(builder,
		"searchentry"));

	// Buttons
	gui.button_hash = GTK_BUTTON(gui_get_object(builder,
		"button_hash"));
	gui.button_stop = GTK_BUTTON(gui_get_object(builder,
		"button_stop"));

	// Progress Bars
	gui.progressbar = GTK_PROGRESS_BAR(gui_get_object(builder,
		"progressbar"));
	gui.progressbar_list = GTK_PROGRESS_BAR(gui_get_object(builder,
		"progressbar_list"));

	// Preferences
	gui.prefs.window = GTK_WINDOW(gui_get_object(builder,
		"prefs_window"));
	gui.prefs.eventcontrollerkey = GTK_EVENT_CONTROLLER_KEY(gui_get_object(builder,
		"prefs_eventcontrollerkey"));
	g_object_ref(gui.prefs.eventcontrollerkey);
	gui.prefs.grid = GTK_GRID(gui_get_object(builder,
		"prefs_grid"));
	gui.prefs.togglebutton_show_hmac = GTK_TOGGLE_BUTTON(gui_get_object(builder,
		"prefs_togglebutton_show_hmac"));
	gui.prefs.combobox_format = GTK_COMBO_BOX(gui_get_object(builder,
		"prefs_combobox_format"));
}

static void gui_init_hash_funcs(void)
{
	for (int i = 0, supported = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		// File view func labels
		gui.hash_widgets[i].label_file = GTK_MODEL_BUTTON(gtk_model_button_new());
		gtk_button_set_relief(GTK_BUTTON(gui.hash_widgets[i].label_file),
			GTK_RELIEF_NORMAL);
		gtk_container_add(GTK_CONTAINER(gui.vbox_outputlabels),
			GTK_WIDGET(gui.hash_widgets[i].label_file));

		// Text view func labels
		gui.hash_widgets[i].label_text = GTK_LABEL(gtk_label_new(NULL));
		gtk_widget_set_halign(GTK_WIDGET(gui.hash_widgets[i].label_text),
			GTK_ALIGN_START);
		gtk_container_add(GTK_CONTAINER(gui.vbox_outputlabels),
			GTK_WIDGET(gui.hash_widgets[i].label_text));

		// File view digests
		gui.hash_widgets[i].entry_file = GTK_ENTRY(gtk_entry_new());
		gtk_container_add(GTK_CONTAINER(gui.vbox_digests_file),
			GTK_WIDGET(gui.hash_widgets[i].entry_file));
		gtk_editable_set_editable(GTK_EDITABLE(gui.hash_widgets[i].entry_file),
			false);
		gtk_entry_set_icon_activatable(gui.hash_widgets[i].entry_file,
			GTK_ENTRY_ICON_SECONDARY, false);

		// Text view digests
		gui.hash_widgets[i].entry_text = GTK_ENTRY(gtk_entry_new());
		gtk_container_add(GTK_CONTAINER(gui.vbox_digests_text),
			GTK_WIDGET(gui.hash_widgets[i].entry_text));
		gtk_editable_set_editable(GTK_EDITABLE(gui.hash_widgets[i].entry_text),
			false);
		gtk_entry_set_icon_activatable(gui.hash_widgets[i].entry_text,
			GTK_ENTRY_ICON_SECONDARY, false);

		// File list treeview popup menu
		gui.hash_widgets[i].menuitem_treeview_copy =
			GTK_MENU_ITEM(gtk_menu_item_new_with_label(hash.funcs[i].name));
		gtk_menu_shell_append(GTK_MENU_SHELL(gui.menu_treeview_copy),
			GTK_WIDGET(gui.hash_widgets[i].menuitem_treeview_copy));

		// Prefs checkbuttons
		gui.hash_widgets[i].button = GTK_TOGGLE_BUTTON(
			gtk_check_button_new_with_label(hash.funcs[i].name));
		gtk_grid_attach(gui.prefs.grid,
			GTK_WIDGET(gui.hash_widgets[i].button),
			supported % 3, // column
			supported / 3, // row
			1, 1); // width, height

		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].button), true);

		supported++;
	}
}

static void gui_init_bind_view_visible(void)
{
	const struct {
		GtkToggleButton *button;
		GtkWidget *widget;
		const bool invert;
	} bindings[] = {
		{ gui.togglebutton_view_file, GTK_WIDGET(gui.label_file), false },
		{ gui.togglebutton_view_file, GTK_WIDGET(gui.chooser.button), false },
		{ gui.togglebutton_view_file, GTK_WIDGET(gui.entry_check_file), false },
		{ gui.togglebutton_view_file, GTK_WIDGET(gui.vbox_digests_file), false },

		{ gui.togglebutton_view_text, GTK_WIDGET(gui.label_text), false },
		{ gui.togglebutton_view_text, GTK_WIDGET(gui.entry_text), false },
		{ gui.togglebutton_view_text, GTK_WIDGET(gui.entry_check_text), false },
		{ gui.togglebutton_view_text, GTK_WIDGET(gui.vbox_digests_text), false },
		{ gui.togglebutton_view_text, GTK_WIDGET(gui.button_hash), true },

		{ gui.togglebutton_view_file_list, GTK_WIDGET(gui.box_buttons), false },
		{ gui.togglebutton_view_file_list, GTK_WIDGET(gui.vbox_list), false },
		{ gui.togglebutton_view_file_list, GTK_WIDGET(gui.vbox_single), true },

		{ gui.togglebutton_search, GTK_WIDGET(gui.searchentry), false },
	};

	for (size_t i = 0; i < G_N_ELEMENTS(bindings); i++) {
		g_object_bind_property(bindings[i].button, "active", bindings[i].widget, "visible",
			G_BINDING_SYNC_CREATE | (bindings[i].invert ? G_BINDING_INVERT_BOOLEAN : 0));
	}
}

void gui_init(void)
{
	g_assert(g_application_id_is_valid(APPLICATION_ID));

	g_set_prgname(APPLICATION_ID); // Matches .desktop
	g_set_application_name(PACKAGE_NAME);

	gui.application = gtk_application_new(APPLICATION_ID, G_APPLICATION_NON_UNIQUE);

	GError *error = NULL;

	if (!g_application_register(G_APPLICATION(gui.application), NULL, &error))
		g_error("%s", error->message);

	GtkBuilder *builder = gtk_builder_new();
	if (!gtk_builder_add_from_resource(builder, GUI_RESOURCE_WINDOW, &error))
		g_error("%s", error->message);
	if (!gtk_builder_add_from_resource(builder, GUI_RESOURCE_PREFS, &error))
		g_error("%s", error->message);
	gui_init_objects(builder);
	g_object_unref(builder);

	gtk_window_set_application(GTK_WINDOW(gui.window), gui.application);
	gtk_window_set_transient_for(gui.prefs.window, GTK_WINDOW(gui.window));

	const GtkTargetEntry targets[] = {
		{ (char *)"text/uri-list", 0, 0 }
	};
	gtk_drag_dest_set(GTK_WIDGET(gui.chooser.button), GTK_DEST_DEFAULT_ALL, targets,
		G_N_ELEMENTS(targets), GDK_ACTION_COPY);

	gui_init_bind_view_visible();
	gui_init_hash_funcs();
	callbacks_actions_init();
	list_init();

	gui_set_state(GUI_STATE_IDLE);
}

void gui_chooser_set_file(GFile *file)
{
	g_free(gui.chooser.uri);
	gui.chooser.uri = g_file_get_uri(file);

	GError *error = NULL;
	GFileInfo *info = g_file_query_info(file,
		G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME "," G_FILE_ATTRIBUTE_STANDARD_ICON,
		G_FILE_QUERY_INFO_NONE, NULL, &error);
	if (info) {
		if (g_file_info_has_attribute(info, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME) &&
			g_file_info_has_attribute(info, G_FILE_ATTRIBUTE_STANDARD_ICON))
		{
			gtk_label_set_text(gui.chooser.label, g_file_info_get_display_name(info));
			gtk_image_set_from_gicon(gui.chooser.image, g_file_info_get_icon(info),
				GTK_ICON_SIZE_BUTTON);
		} else {
			char *pname = g_file_get_parse_name(file);
			gtk_label_set_text(gui.chooser.label, pname);
			g_free(pname);

			GIcon *icon = g_content_type_get_icon("application/octet-stream");
			gtk_image_set_from_gicon(gui.chooser.image, icon, GTK_ICON_SIZE_BUTTON);
			g_object_unref(icon);
		}
		g_object_unref(info);
	} else {
		char *pname = g_file_get_parse_name(file);
		gtk_label_set_text(gui.chooser.label, pname);
		g_free(pname);

		const char *icon_name = g_error_matches(error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND) ?
			GUI_ICON_FILE_MISSING : GUI_ICON_FILE_ERROR;
		gtk_image_set_from_icon_name(gui.chooser.image, icon_name, GTK_ICON_SIZE_BUTTON);
		g_clear_error(&error);
	}

	gui_clear_messages(GTK_MESSAGE_ERROR);
	gui_clear_digests();

	gui_action_win_hash_set_enabled(gtkhash_hash_func_count_enabled(hash.funcs));
}

void gui_chooser_set_uri(const char *uri)
{
	GFile *file = g_file_new_for_uri(uri);
	gui_chooser_set_file(file);
	g_object_unref(file);
}

unsigned int gui_add_ud_list(GSList *ud_list, const enum gui_view_e view, GPtrArray *warnings)
{
	g_assert(ud_list || warnings);

	if (!ud_list) {
		gui_show_messages(warnings, GTK_MESSAGE_WARNING);
		return 0;
	}

	enum gui_view_e target = view;
	if (!GUI_VIEW_IS_VALID(target))
		target = (g_slist_length(ud_list) > 1) ? GUI_VIEW_FILE_LIST : GUI_VIEW_FILE;

	unsigned int added_n = 0;

	if (target == GUI_VIEW_FILE) {
		struct uri_digest_s *ud = ud_list->data;

		if (!GUI_VIEW_IS_VALID(view))
			gui_set_view(GUI_VIEW_FILE);

		gui_chooser_set_uri(ud->uri);
		added_n = 1;

		if (ud->digest)
			gtk_entry_set_text(gui.entry_check_file, ud->digest);
	} else {
		if (!GUI_VIEW_IS_VALID(view))
			gui_set_view(GUI_VIEW_FILE_LIST);

		for (GSList *p = ud_list; p; p = p->next) {
			struct uri_digest_s *ud = p->data;
			list_append_row(ud->uri, ud->digest, NULL, NULL);
			added_n++;
		}
		list_update();
	}

	gui_show_messages(warnings, GTK_MESSAGE_WARNING);

	return added_n;
}

void gui_add_check(const char *check)
{
	g_assert(check && *check);

	char *filtered = gtkhash_filter_digest_chars(check, strlen(check));

	if (strlen(filtered) != strlen(check))
		g_message(_("Discarding invalid characters from digest"));

	gtk_entry_set_text(gui.entry_check_file, filtered);
	gtk_entry_set_text(gui.entry_check_text, filtered);

	g_free(filtered);
}

void gui_add_text(const char *text)
{
	g_assert(text);

	gtk_entry_set_text(gui.entry_text, text);

	gui_set_view(GUI_VIEW_TEXT);
	gui_update();

	gtk_editable_set_position(GTK_EDITABLE(gui.entry_text), -1);
}

int gui_run(void)
{
	// Set default view
	if (!GUI_VIEW_IS_VALID(gui.view)) {
		gui_set_view(GUI_VIEW_FILE);
		gui_update();
	}

	// Connect signals to start handling events
	callbacks_init();

	const int status = g_application_run(G_APPLICATION(gui.application), 0, NULL);

	hash_file_stop();
	while (gui.state != GUI_STATE_IDLE)
		g_main_context_iteration(NULL, true);

	return status;
}

void gui_deinit(void)
{
	list_deinit();
	gtk_widget_destroy(GTK_WIDGET(gui.window));
	g_clear_object(&gui.menu_treeview);
	g_clear_object(&gui.prefs.eventcontrollerkey);

	while (g_main_context_pending(NULL))
		g_main_context_iteration(NULL, false);

	g_clear_object(&gui.application);
	g_clear_pointer(&gui.chooser.uri, g_free);
}

void gui_set_view(const enum gui_view_e view)
{
	g_assert(GUI_VIEW_IS_VALID(view));

	if (view == gui.view)
		return;

	gui.view = view;

	switch (view) {
		case GUI_VIEW_FILE:
			gtk_toggle_button_set_active(gui.togglebutton_view_file, true);
			break;
		case GUI_VIEW_TEXT:
			gtk_toggle_button_set_active(gui.togglebutton_view_text, true);
			break;
		case GUI_VIEW_FILE_LIST:
			gtk_toggle_button_set_active(gui.togglebutton_view_file_list, true);
			break;
		default:
			g_assert_not_reached();
	}
}

void gui_set_digest_format(const enum digest_format_e format)
{
	g_assert(DIGEST_FORMAT_IS_VALID(format));

	gtk_combo_box_set_active(gui.prefs.combobox_format, format);
}

enum digest_format_e gui_get_digest_format(void)
{
	enum digest_format_e format = gtk_combo_box_get_active(gui.prefs.combobox_format);
	g_assert(DIGEST_FORMAT_IS_VALID(format));

	return format;
}

const uint8_t *gui_get_hmac_key(size_t *key_size)
{
	g_assert(key_size);

	const uint8_t *hmac_key = NULL;
	*key_size = 0;

	switch (gui.view) {
		case GUI_VIEW_FILE:
			if (gtk_toggle_button_get_active(gui.togglebutton_hmac_file)) {
				GtkEntryBuffer *buffer = gtk_entry_get_buffer(
					gui.entry_hmac_file);

				hmac_key = (uint8_t *)gtk_entry_get_text(gui.entry_hmac_file);
				*key_size = gtk_entry_buffer_get_bytes(buffer);
			}
			break;
		case GUI_VIEW_TEXT:
			if (gtk_toggle_button_get_active(gui.togglebutton_hmac_text)) {
				GtkEntryBuffer *buffer = gtk_entry_get_buffer(
					gui.entry_hmac_text);

				hmac_key = (uint8_t *)gtk_entry_get_text(gui.entry_hmac_text);
				*key_size = gtk_entry_buffer_get_bytes(buffer);
			}
			break;
		case GUI_VIEW_FILE_LIST: // TODO
			break;
		default:
			g_assert_not_reached();
	}

	return hmac_key;
}

static void gui_action_win_save_as_set_enabled(void)
{
	if (gui.state == GUI_STATE_BUSY) {
		g_simple_action_set_enabled(gui.action_win_save_as, false);
		return;
	}

	bool sensitive = false;

	switch (gui.view) {
		case GUI_VIEW_FILE:
			for (int i = 0; i < HASH_FUNCS_N; i++) {
				if (hash.funcs[i].enabled &&
					*gtk_entry_get_text(gui.hash_widgets[i].entry_file))
				{
					sensitive = true;
					break;
				}
			}
			break;
		case GUI_VIEW_FILE_LIST:
			sensitive = (list_get_store_rows() > 0);
			break;
		default:
			sensitive = false;
	}

	g_simple_action_set_enabled(gui.action_win_save_as, sensitive);
}

void gui_action_win_hash_set_enabled(const bool enabled)
{
	g_simple_action_set_enabled(gui.action_win_hash, enabled && (gui.state != GUI_STATE_BUSY));
}

void gui_enable_hash_func(const enum hash_func_e id)
{
	g_assert(HASH_FUNC_IS_VALID(id));

	if (hash.funcs[id].supported)
		gtk_toggle_button_set_active(gui.hash_widgets[id].button, true);
}

void gui_disable_hash_func(const enum hash_func_e id)
{
	g_assert(HASH_FUNC_IS_VALID(id));

	if (hash.funcs[id].supported)
		gtk_toggle_button_set_active(gui.hash_widgets[id].button, false);
}

void gui_update_hash_func_labels(const bool hmac_enabled)
{
	g_assert(gui.view != GUI_VIEW_FILE_LIST);

	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].enabled)
			continue;

		char *label = g_strdup_printf("%s:",
			(hmac_enabled && hash.funcs[i].hmac_supported) ?
			hash.funcs[i].hmac_name : hash.funcs[i].name);

		if (gui.view == GUI_VIEW_FILE)
			g_object_set(gui.hash_widgets[i].label_file, "text", label, NULL);
		else
			gtk_label_set_text(gui.hash_widgets[i].label_text, label);

		g_free(label);
	}
}

void gui_update_hash_funcs(void)
{
	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		const bool enabled = gtk_toggle_button_get_active(gui.hash_widgets[i].button);
		const bool clear_digests = hash.funcs[i].enabled && !enabled;

		hash.funcs[i].enabled = enabled;

		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].label_file),
			hash.funcs[i].enabled && gui.view == GUI_VIEW_FILE);
		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].label_text),
			hash.funcs[i].enabled && gui.view == GUI_VIEW_TEXT);
		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].entry_file),
			hash.funcs[i].enabled);
		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].entry_text),
			hash.funcs[i].enabled);
		gtk_widget_set_visible(GTK_WIDGET(gui.hash_widgets[i].menuitem_treeview_copy),
			hash.funcs[i].enabled);

		if (clear_digests) {
			// The func could be re-enabled later with different input
			gtk_entry_set_text(gui.hash_widgets[i].entry_file, "");
			gtk_entry_set_text(gui.hash_widgets[i].entry_text, "");
			list_clear_digests_func(i);
		}
	}
}

static void gui_update_hmac(void)
{
	bool enabled = gtk_toggle_button_get_active(gui.prefs.togglebutton_show_hmac);
	bool active = false;

	switch (gui.view) {
		case GUI_VIEW_FILE:
			gtk_widget_set_visible(GTK_WIDGET(gui.entry_hmac_text), false);
			gtk_widget_set_visible(GTK_WIDGET(gui.togglebutton_hmac_text), false);
			gtk_widget_set_visible(GTK_WIDGET(gui.entry_hmac_file), enabled);
			gtk_widget_set_visible(GTK_WIDGET(gui.togglebutton_hmac_file), enabled);

			active = gtk_toggle_button_get_active(gui.togglebutton_hmac_file);
			gtk_widget_set_sensitive(GTK_WIDGET(gui.entry_hmac_file), active);

			if (active && !enabled) {
				gtk_toggle_button_set_active(gui.togglebutton_hmac_file, false);
				active = false;
			}
			break;
		case GUI_VIEW_TEXT:
			gtk_widget_set_visible(GTK_WIDGET(gui.entry_hmac_file), false);
			gtk_widget_set_visible(GTK_WIDGET(gui.togglebutton_hmac_file), false);
			gtk_widget_set_visible(GTK_WIDGET(gui.entry_hmac_text), enabled);
			gtk_widget_set_visible(GTK_WIDGET(gui.togglebutton_hmac_text), enabled);

			active = gtk_toggle_button_get_active(gui.togglebutton_hmac_text);
			gtk_widget_set_sensitive(GTK_WIDGET(gui.entry_hmac_text), active);

			if (active && !enabled) {
				gtk_toggle_button_set_active(gui.togglebutton_hmac_text, false);
				active = false;
			}
			break;
		default:
			g_assert_not_reached();
	}

	gui_update_hash_func_labels(active);
}

static void gui_update_messages(void)
{
	GList *infobars = gtk_container_get_children(GTK_CONTAINER(gui.box_messages));

	for (GList *i = infobars; i; i = i->next) {
		GtkInfoBar *infobar = GTK_INFO_BAR(i->data);
		const bool revealed = gtk_info_bar_get_revealed(infobar);
		const GtkMessageType type = gtk_info_bar_get_message_type(infobar);

		gtk_widget_set_visible(GTK_WIDGET(infobar), !revealed ||
			(type == GTK_MESSAGE_WARNING) || (gui.view == GUI_VIEW_FILE));
	}

	g_list_free(infobars);
}

void gui_update(void)
{
	// Must call gui_set_view() before this
	g_assert(GUI_VIEW_IS_VALID(gui.view));
	g_assert(gui.state == GUI_STATE_IDLE);

	gui_update_hash_funcs();
	const bool funcs_enabled = gtkhash_hash_func_count_enabled(hash.funcs);

	if ((gui.view == GUI_VIEW_FILE) || (gui.view == GUI_VIEW_TEXT)) {
		gui_update_hmac();

		g_simple_action_set_enabled(gui.action_win_add, false);
		g_simple_action_set_enabled(gui.action_win_remove, false);
		g_simple_action_set_enabled(gui.action_win_clear, false);
	}

	g_simple_action_set_enabled(gui.action_win_select_file, gui.view == GUI_VIEW_FILE);

	switch (gui.view) {
		case GUI_VIEW_FILE:
			gui_action_win_hash_set_enabled(gui.chooser.uri && funcs_enabled);
			break;
		case GUI_VIEW_TEXT:
			gui_action_win_hash_set_enabled(false);
			g_simple_action_set_enabled(gui.action_win_stop, false);

			gtk_widget_grab_focus(GTK_WIDGET(gui.entry_text));

			if (funcs_enabled)
				hash_string();
			break;
		case GUI_VIEW_FILE_LIST:
			list_update();
			list_update_status_now();
			break;
		default:
			g_assert_not_reached();
	}

	gui_update_messages();
	gui_check_digests();
	gui_action_win_save_as_set_enabled();
}

void gui_clear_digests(void)
{
	switch (gui.view) {
		case GUI_VIEW_FILE:
			for (int i = 0; i < HASH_FUNCS_N; i++) {
				if (!hash.funcs[i].supported)
					continue;
				gtk_entry_set_text(gui.hash_widgets[i].entry_file, "");
			}
			gui_check_digests();
			break;
		case GUI_VIEW_TEXT:
			for (int i = 0; i < HASH_FUNCS_N; i++) {
				if (!hash.funcs[i].supported)
					continue;
				gtk_entry_set_text(gui.hash_widgets[i].entry_text, "");
			}
			gui_check_digests();
			break;
		case GUI_VIEW_FILE_LIST:
			list_clear_digests();
			break;
		default:
			g_assert_not_reached();
	}

	gui_action_win_save_as_set_enabled();
}

void gui_clear_all_digests(void)
{
	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		gtk_entry_set_text(gui.hash_widgets[i].entry_file, "");
		gtk_entry_set_text(gui.hash_widgets[i].entry_text, "");
	}

	list_clear_digests();

	gui_action_win_save_as_set_enabled();
}

void gui_check_digests(void)
{
	const char *icon_in = NULL;
	GtkEntry *entry_check = NULL;

	switch (gui.view) {
		case GUI_VIEW_TEXT:
			entry_check = gui.entry_check_text;
			break;
		case GUI_VIEW_FILE:
			entry_check = gui.entry_check_file;
			break;
		case GUI_VIEW_FILE_LIST:
			list_check_all_digests();
			return;
		default:
			g_assert_not_reached();
	}

	const enum digest_format_e format = gui_get_digest_format();
	const char *str_in = gtk_entry_get_text(entry_check);

	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		GtkEntry *entry = NULL;

		switch (gui.view) {
			case GUI_VIEW_TEXT:
				entry = gui.hash_widgets[i].entry_text;
				break;
			case GUI_VIEW_FILE:
				entry = gui.hash_widgets[i].entry_file;
				break;
			default:
				g_assert_not_reached();
		}

		const char *str_out = gtk_entry_get_text(entry);
		const char *icon_out = NULL;

		if (hash.funcs[i].enabled && *str_in && gtkhash_digest_format_compare(str_in, str_out, format)) {
			icon_out = GUI_ICON_CHECK_MATCH;
			icon_in = GUI_ICON_CHECK_MATCH;
		}
		gtk_entry_set_icon_from_icon_name(entry, GTK_ENTRY_ICON_SECONDARY, icon_out);
	}

	gtk_entry_set_icon_from_icon_name(entry_check, GTK_ENTRY_ICON_SECONDARY, icon_in);
}

void gui_set_state(const enum gui_state_e state)
{
	g_assert(GUI_STATE_IS_VALID(state));
	g_assert(state != gui.state);

	if (gui.view == GUI_VIEW_TEXT)
		g_assert(state != GUI_STATE_BUSY);

	gui.state = state;

	const bool busy = (state == GUI_STATE_BUSY);

	gtk_widget_set_visible(GTK_WIDGET(gui.button_stop), busy);
	g_simple_action_set_enabled(gui.action_win_stop, busy);

	gtk_widget_set_visible(GTK_WIDGET(gui.button_hash), !busy);
	if (gui.view == GUI_VIEW_FILE) {
		const bool funcs_enabled = gtkhash_hash_func_count_enabled(hash.funcs);
		gui_action_win_hash_set_enabled(gui.chooser.uri && funcs_enabled);
	} else if (gui.view == GUI_VIEW_TEXT)
		gui_action_win_hash_set_enabled(false);

	gtk_progress_bar_set_fraction(gui.progressbar, 0.0);
	gtk_progress_bar_set_text(gui.progressbar, " ");
	gtk_progress_bar_set_fraction(gui.progressbar_list, 0.0);
	gtk_widget_set_visible(GTK_WIDGET(gui.progressbar), busy && gui.view != GUI_VIEW_FILE_LIST);
	gtk_widget_set_visible(GTK_WIDGET(gui.progressbar_list), busy && gui.view == GUI_VIEW_FILE_LIST);

	gtk_widget_set_sensitive(GTK_WIDGET(gui.label_file), !busy);
	g_simple_action_set_enabled(gui.action_win_select_file, !busy && gui.view == GUI_VIEW_FILE);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.togglebutton_hmac_file), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.entry_hmac_file), !busy &&
		gtk_toggle_button_get_active(gui.togglebutton_hmac_file));
	gtk_widget_set_sensitive(GTK_WIDGET(gui.hbox_output), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.treeview), !busy);

	gtk_widget_set_sensitive(GTK_WIDGET(gui.togglebutton_view_file), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.togglebutton_view_text), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.togglebutton_view_file_list), !busy);
	g_simple_action_set_enabled(gui.action_win_view_next, !busy);
	g_simple_action_set_enabled(gui.action_win_view_prev, !busy);

	gtk_widget_set_sensitive(GTK_WIDGET(gui.prefs.grid), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.prefs.togglebutton_show_hmac), !busy);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.prefs.combobox_format), !busy);

	if (busy)
		gtk_window_set_default(GTK_WINDOW(gui.window), GTK_WIDGET(gui.button_stop));
	else
		gtk_window_set_default(GTK_WINDOW(gui.window), GTK_WIDGET(gui.button_hash));

	if (gui.view == GUI_VIEW_FILE_LIST) {
		list_update();
		list_update_status_now();
	}

	g_simple_action_set_enabled(gui.action_win_open, !busy);
	gui_action_win_save_as_set_enabled();
}

static void gui_message_response(GtkInfoBar *infobar, const int response, G_GNUC_UNUSED void *data)
{
	if (response == GTK_RESPONSE_CLOSE)
		gtk_info_bar_set_revealed(infobar, false);
}

static GtkInfoBar *gui_message_new()
{
	GtkBuilder *builder = gtk_builder_new_from_resource(GUI_RESOURCE_INFOBAR);
	GtkInfoBar *infobar = GTK_INFO_BAR(gui_get_object(builder, "infobar"));

	g_object_set_data(G_OBJECT(infobar), "x-label", gui_get_object(builder, "label"));
	g_signal_connect(infobar, "response", G_CALLBACK(gui_message_response), NULL);

	gtk_container_add(GTK_CONTAINER(gui.box_messages), GTK_WIDGET(infobar));
	g_object_unref(builder);

	return infobar;
}

void gui_show_message(const char * const message, const GtkMessageType type)
{
	g_assert(message);

	g_message("%s", message);

	GList *infobars = gtk_container_get_children(GTK_CONTAINER(gui.box_messages));
	GtkInfoBar *infobar_old = NULL;
	GtkInfoBar *infobar_new = NULL;
	unsigned int open_n = 0;

	for (GList *i = infobars; i; i = i->next) {
		GtkLabel *label = GTK_LABEL(g_object_get_data(G_OBJECT(i->data), "x-label"));

		if ((gtk_info_bar_get_message_type(GTK_INFO_BAR(i->data)) == type) &&
			(g_strcmp0(gtk_label_get_text(label), message) == 0))
		{
			if (gtk_info_bar_get_revealed(GTK_INFO_BAR(i->data))) {
				// The new message is a duplicate of this one, so move it back to the top
				gtk_box_reorder_child(GTK_BOX(gui.box_messages), GTK_WIDGET(i->data), 0);
				g_list_free(infobars);
				return;
			}
		}

		if (gtk_info_bar_get_revealed(GTK_INFO_BAR(i->data))) {
			open_n++;
			infobar_old = GTK_INFO_BAR(i->data);
		} else if (!infobar_new)
			infobar_new = GTK_INFO_BAR(i->data);
	}

	g_list_free(infobars);

	if (open_n >= GUI_MESSAGES_MAX)
		gtk_info_bar_set_revealed(infobar_old, false);

	if (!infobar_new)
		infobar_new = gui_message_new();

	gtk_info_bar_set_message_type(infobar_new, type);
	gtk_label_set_text(GTK_LABEL(g_object_get_data(G_OBJECT(infobar_new), "x-label")), message);

	// Move the new message to the top
	gtk_box_reorder_child(GTK_BOX(gui.box_messages), GTK_WIDGET(infobar_new), 0);

	gtk_info_bar_set_revealed(infobar_new, true);
}

void gui_show_messages(GPtrArray *messages, const GtkMessageType type)
{
	if (!messages)
		return;

	for (unsigned int i = 0; i < messages->len; i++)
		gui_show_message(g_ptr_array_index(messages, i), type);
}

void gui_clear_messages(const GtkMessageType type)
{
	GList *infobars = gtk_container_get_children(GTK_CONTAINER(gui.box_messages));

	for (GList *i = infobars; i; i = i->next)
		if (gtk_info_bar_get_message_type(GTK_INFO_BAR(i->data)) == type)
			gtk_info_bar_set_revealed(GTK_INFO_BAR(i->data), false);

	g_list_free(infobars);

	gui_update_messages();
}

bool gui_is_maximised(void)
{
	GdkWindow *window = gtk_widget_get_window(GTK_WIDGET(gui.window));

	if (!window)
		return false;

	GdkWindowState state = gdk_window_get_state(window);

	return (state & GDK_WINDOW_STATE_MAXIMIZED);
}

void gui_start_hash(void)
{
	if (!gtkhash_hash_func_count_enabled(hash.funcs))
		return;

	switch (gui.view) {
		case GUI_VIEW_FILE:
			if (!gui.chooser.uri)
				return;
			gui_set_state(GUI_STATE_BUSY);
			hash_file_start(gui.chooser.uri);
			break;
		case GUI_VIEW_FILE_LIST: {
			GPtrArray *iters = list_get_visible_iters();
			if (!iters->len) {
				g_ptr_array_free(iters, true);
				return;
			}
			gui_set_state(GUI_STATE_BUSY);
			hash_file_list_start(iters);
			break;
		}
		default:
			g_assert_not_reached();
	}
}

void gui_stop_hash(void)
{
	g_assert(gui.view != GUI_VIEW_TEXT);

	g_simple_action_set_enabled(gui.action_win_stop, false);
	hash_file_stop();
}

static gboolean gui_file_filter_func(const GtkFileFilterInfo *info, G_GNUC_UNUSED void *data)
{
	if (!info || !info->uri)
		return false;

	GFile *file = g_file_new_for_uri(info->uri);
	const bool match = check_file_type_match(file, NULL);
	g_object_unref(file);

	return match;
}

void gui_add_file_chooser_filters(GtkFileChooser *chooser)
{
	GtkFileFilter *filter = NULL;

	filter = gtk_file_filter_new();
	gtk_file_filter_set_name(filter, _("Checksum Files (*.sha256, *.sfv, …)"));
	gtk_file_filter_add_mime_type(filter, "text/x-md5");
	gtk_file_filter_add_mime_type(filter, "text/x-sha1");
	gtk_file_filter_add_mime_type(filter, "text/x-sha256");
	gtk_file_filter_add_mime_type(filter, "text/x-sha512");
	gtk_file_filter_add_mime_type(filter, "text/x-blake2");
	gtk_file_filter_add_mime_type(filter, "text/x-blake3");
	gtk_file_filter_add_mime_type(filter, "text/x-sfv");
	gtk_file_filter_add_custom(filter, GTK_FILE_FILTER_URI, gui_file_filter_func, NULL, NULL);
	gtk_file_chooser_add_filter(chooser, filter); // Takes ownership

	filter = gtk_file_filter_new();
	gtk_file_filter_set_name(filter, _("All Files"));
	gtk_file_filter_add_pattern(filter, "*");
	gtk_file_chooser_add_filter(chooser, filter); // Takes ownership
}
