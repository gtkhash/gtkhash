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
#include <string.h>
#include <stdbool.h>
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#include <gdk/gdk.h>

#include "callbacks.h"
#include "gui.h"
#include "hash.h"
#include "prefs.h"
#include "list.h"
#include "check.h"
#include "uri-digest.h"
#include "hash/hash-string.h"
#include "util/util.h"

static void on_application_activate(G_GNUC_UNUSED GApplication *application,
	G_GNUC_UNUSED void *data)
{
	gtk_window_present(GTK_WINDOW(gui.window));
}

static void on_action_app_quit(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	gtk_widget_set_visible(GTK_WIDGET(gui.window), false);
	g_application_quit(G_APPLICATION(gui.application));
}

static gboolean on_window_delete_event(GtkWidget *widget, G_GNUC_UNUSED GdkEvent *event,
	G_GNUC_UNUSED void *data)
{
	gtk_widget_set_visible(widget, false);
	g_application_quit(G_APPLICATION(gui.application));

	return GDK_EVENT_STOP;
}

static void on_action_win_close(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	gtk_window_close(GTK_WINDOW(gui.window));
}

static void on_action_win_open_response(GtkFileChooser *chooser, const int response_id,
	G_GNUC_UNUSED void *data)
{
	if (response_id == GTK_RESPONSE_ACCEPT) {
		GSList *files = gtk_file_chooser_get_files(chooser);
		GSList *ud_list = NULL;
		GPtrArray *warnings = g_ptr_array_new_with_free_func(g_free);

		for (GSList *p = files; p; p = p->next) {
			enum hash_func_e hint_id = HASH_FUNC_INVALID;
			check_file_type_match(p->data, &hint_id);
			ud_list = check_file_load(ud_list, p->data, hint_id, warnings);
		}

		ud_list = g_slist_reverse(ud_list);

		if (gui.view == GUI_VIEW_FILE_LIST)
			gui_add_ud_list(ud_list, GUI_VIEW_FILE_LIST, warnings);
		else
			gui_add_ud_list(ud_list, GUI_VIEW_INVALID, warnings);

		gui_update();

		g_ptr_array_free(warnings, true);
		uri_digest_list_free_full(ud_list);

		g_slist_free_full(files, g_object_unref);
	}

	gtk_widget_destroy(GTK_WIDGET(chooser));
}

static void on_action_win_open(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	GtkFileChooser *chooser = GTK_FILE_CHOOSER(gtk_file_chooser_dialog_new(
		_("Open Checksum File"), GTK_WINDOW(gui.window), GTK_FILE_CHOOSER_ACTION_OPEN,
		_("_Cancel"), GTK_RESPONSE_CANCEL,
		_("_Open"), GTK_RESPONSE_ACCEPT,
		NULL));

	gtk_file_chooser_set_select_multiple(chooser, true);
	gtk_file_chooser_set_local_only(chooser, false);

	gui_add_file_chooser_filters(chooser);

	g_signal_connect(chooser, "response", G_CALLBACK(on_action_win_open_response), NULL);
	gtk_window_set_modal(GTK_WINDOW(chooser), true);
	gtk_window_present(GTK_WINDOW(chooser));
}

static void on_action_win_save_as_response(GtkFileChooser *chooser, const int response_id,
	G_GNUC_UNUSED void *data)
{
	if (response_id == GTK_RESPONSE_ACCEPT) {
		GFile *file = gtk_file_chooser_get_file(chooser);
		if (file) {
			GPtrArray *errors = g_ptr_array_new_with_free_func(g_free);

			check_file_save(file, errors);
			gui_show_messages(errors, GTK_MESSAGE_ERROR);

			g_ptr_array_free(errors, true);
			g_object_unref(file);
		}
	}

	g_object_unref(chooser);
}

static void on_action_win_save_as(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	GtkFileChooser *chooser = GTK_FILE_CHOOSER(gtk_file_chooser_native_new(
		_("Save Checksum File"), GTK_WINDOW(gui.window), GTK_FILE_CHOOSER_ACTION_SAVE,
		_("_Save"), _("_Cancel")));

	gtk_file_chooser_set_local_only(chooser, false);
	gtk_file_chooser_set_do_overwrite_confirmation(chooser, true);

	gui_add_file_chooser_filters(chooser);

	g_signal_connect(chooser, "response", G_CALLBACK(on_action_win_save_as_response), NULL);
	gtk_native_dialog_set_modal(GTK_NATIVE_DIALOG(chooser), true);
	gtk_native_dialog_show(GTK_NATIVE_DIALOG(chooser));
}

static void on_action_win_stop(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	if (gtk_window_get_focus(GTK_WINDOW(gui.window)) == GTK_WIDGET(gui.searchentry)) {
		gtk_toggle_button_set_active(gui.togglebutton_search, false);
		return;
	}

	gui_stop_hash();
}

static void on_action_app_prefs(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	gtk_window_present(gui.prefs.window);
}

static void on_action_win_view_next(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	g_assert(GUI_VIEW_IS_VALID(gui.view));

	gui_set_view((gui.view + 1) % GUI_VIEWS_N);
}

static void on_action_win_view_prev(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	g_assert(GUI_VIEW_IS_VALID(gui.view));

	gui_set_view((gui.view + GUI_VIEWS_N - 1) % GUI_VIEWS_N);
}

static void on_togglebutton_view_toggled(GtkToggleButton *button, G_GNUC_UNUSED void *data)
{
	if (!gtk_toggle_button_get_active(button))
		return;

	if (button == gui.togglebutton_view_file)
		gui_set_view(GUI_VIEW_FILE);
	else if (button == gui.togglebutton_view_file_list)
		gui_set_view(GUI_VIEW_FILE_LIST);
	else if (button == gui.togglebutton_view_text)
		gui_set_view(GUI_VIEW_TEXT);

	gui_update();
}

static void on_action_app_about(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	static const char * const artists[] = {
		"Icon derived from GTK Logo "
		"https://wiki.gnome.org/Projects/GTK/Logo",
		NULL
	};

	static const char * const authors[] = {
		"Tristan Heaven <tristan@tristanheaven.net>",
		NULL
	};

	const char *snap_version = NULL;
	if (g_strcmp0(g_getenv("SNAP_NAME"), PACKAGE) == 0)
		snap_version = g_getenv("SNAP_VERSION");

	char *version = g_markup_printf_escaped("%s",
		snap_version ? snap_version : VERSION);

	gtk_show_about_dialog(
			GTK_WINDOW(gui.window),
			"artists", artists,
			"authors", authors,
			"license-type", GTK_LICENSE_GPL_2_0,
			"logo-icon-name", APPLICATION_ID,
			"program-name", PACKAGE_NAME,
			"translator-credits", _("translator-credits"),
			"version", version,
			"website", "https://github.com/gtkhash/gtkhash",
			NULL);

	g_free(version);
}

static void on_chooser_button_drag_data_received(G_GNUC_UNUSED GtkWidget *widget,
	GdkDragContext *context, G_GNUC_UNUSED int x, G_GNUC_UNUSED int y, GtkSelectionData *selection,
	G_GNUC_UNUSED unsigned int info, unsigned int t, G_GNUC_UNUSED void *data)
{
	char **uris = gtk_selection_data_get_uris(selection);
	if (!uris || !uris[0]) {
		g_strfreev(uris);
		gtk_drag_finish(context, false, false, t);
		return;
	}

	gui_chooser_set_uri(uris[0]);
	g_strfreev(uris);
	gtk_drag_finish(context, true, false, t);
}

static void on_action_win_select_file_response(GtkFileChooser *chooser, const int response_id,
	G_GNUC_UNUSED void *data)
{
	if (response_id == GTK_RESPONSE_ACCEPT) {
		GFile *file = gtk_file_chooser_get_file(chooser);
		if (file) {
			gui_chooser_set_file(file);
			g_object_unref(file);
		}
	}

	gtk_widget_destroy(GTK_WIDGET(chooser));
}

static void on_action_win_select_file(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	g_assert(gui.view == GUI_VIEW_FILE);

	GtkFileChooser *chooser = GTK_FILE_CHOOSER(gtk_file_chooser_dialog_new(
		_("Select a File"), GTK_WINDOW(gui.window), GTK_FILE_CHOOSER_ACTION_OPEN,
		_("_Cancel"), GTK_RESPONSE_CANCEL,
		_("_Open"), GTK_RESPONSE_ACCEPT,
		NULL));

	gtk_file_chooser_set_select_multiple(chooser, false);
	gtk_file_chooser_set_local_only(chooser, false);

	if (gui.chooser.uri) {
		GFile *file = g_file_new_for_uri(gui.chooser.uri);
		gtk_file_chooser_set_file(chooser, file, NULL);
		g_object_unref(file);
	}

	g_signal_connect(chooser, "response", G_CALLBACK(on_action_win_select_file_response), NULL);
	gtk_window_set_modal(GTK_WINDOW(chooser), true);
	gtk_window_present(GTK_WINDOW(chooser));
}

static void on_action_win_add_response(GtkFileChooser *chooser, const int response_id,
	G_GNUC_UNUSED void *data)
{
	if (response_id == GTK_RESPONSE_ACCEPT) {
		GSList *files = gtk_file_chooser_get_files(chooser);
		GSList *ud_list = NULL;

		for (GSList *p = files; p; p = p->next) {
			char *uri = g_file_get_uri(p->data);
			ud_list = g_slist_prepend(ud_list, uri_digest_new(uri, NULL));
		}

		if (ud_list) {
			ud_list = g_slist_reverse(ud_list);
			gui_add_ud_list(ud_list, GUI_VIEW_FILE_LIST, NULL);
			uri_digest_list_free_full(ud_list);
		}

		g_slist_free_full(files, g_object_unref);
	}

	gtk_widget_destroy(GTK_WIDGET(chooser));
}

static void on_action_win_add(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	g_assert(gui.view == GUI_VIEW_FILE_LIST);

	GtkFileChooser *chooser = GTK_FILE_CHOOSER(gtk_file_chooser_dialog_new(
		_("Select Files"), GTK_WINDOW(gui.window), GTK_FILE_CHOOSER_ACTION_OPEN,
		_("_Cancel"), GTK_RESPONSE_CANCEL,
		_("_Open"), GTK_RESPONSE_ACCEPT,
		NULL));

	gtk_file_chooser_set_select_multiple(chooser, true);
	gtk_file_chooser_set_local_only(chooser, false);

	g_signal_connect(chooser, "response", G_CALLBACK(on_action_win_add_response), NULL);
	gtk_window_set_modal(GTK_WINDOW(chooser), true);
	gtk_window_present(GTK_WINDOW(chooser));
}

static void on_action_win_remove(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	list_remove_selection();
}

static void on_action_win_clear(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	list_clear();
}

static void on_action_win_menu(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	gtk_button_clicked(GTK_BUTTON(gui.menubutton));
}

static void on_treeselection_changed(GtkTreeSelection *treeselection, G_GNUC_UNUSED void *data)
{
	if (gui.view != GUI_VIEW_FILE_LIST)
		return;

	if (gtk_widget_get_sensitive(GTK_WIDGET(gui.treeview))) {
		const int rows = gtk_tree_selection_count_selected_rows(treeselection);
		g_simple_action_set_enabled(gui.action_win_remove, (rows > 0));
	} else
		g_simple_action_set_enabled(gui.action_win_remove, false);
}

static void show_menu_treeview(GdkEventButton *event)
{
	const int rows = gtk_tree_selection_count_selected_rows(gui.treeselection);

	bool can_copy = false;

	if (rows == 1) {
		for (int i = 0; i < HASH_FUNCS_N; i++) {
			if (!hash.funcs[i].enabled)
				continue;
			char *digest = list_get_selected_digest(i);
			if (digest && *digest) {
				can_copy = true;
				gtk_widget_set_sensitive(GTK_WIDGET(
					gui.hash_widgets[i].menuitem_treeview_copy), true);
			} else {
				gtk_widget_set_sensitive(GTK_WIDGET(
					gui.hash_widgets[i].menuitem_treeview_copy), false);
			}
			g_free(digest);
		}
	}

	gtk_widget_set_sensitive(GTK_WIDGET(gui.menuitem_treeview_copy), can_copy);

	// Needed for win.* actions
	if (!gtk_menu_get_attach_widget(gui.menu_treeview))
		gtk_menu_attach_to_widget(gui.menu_treeview, GTK_WIDGET(gui.treeview), NULL);

	gtk_menu_popup_at_pointer(gui.menu_treeview, (GdkEvent *)event);
}

static gboolean on_treeview_popup_menu(void)
{
	/* Note: Shift+F10 can trigger this, so it's possible for the pointer
	   to be outside the window */

	show_menu_treeview(NULL);

	return true;
}

static gboolean on_treeview_button_press_event(G_GNUC_UNUSED GtkWidget *widget,
	GdkEventButton *event)
{
	if (gdk_event_triggers_context_menu((GdkEvent *)event)) {
		show_menu_treeview(event);
		// Stop processing the event now so the selection won't be changed
		return GDK_EVENT_STOP;
	}

	return GDK_EVENT_PROPAGATE;
}

static gboolean on_treeview_query_tooltip(GtkTreeView *treeview, int x, int y,
	gboolean keyboard_mode, GtkTooltip *tooltip, G_GNUC_UNUSED void *data)
{
	GtkTreeIter filter_iter;
	if (!gtk_tree_view_get_tooltip_context(treeview, &x, &y, keyboard_mode, NULL, NULL, &filter_iter))
		return GDK_EVENT_PROPAGATE;

	char *text = list_get_tooltip(&filter_iter);
	if (!text)
		return GDK_EVENT_PROPAGATE;

	gtk_tooltip_set_text(tooltip, text);

	g_free(text);

	return GDK_EVENT_STOP;
}

static void on_treeview_drag_data_received(GtkWidget *widget, GdkDragContext *context,
	G_GNUC_UNUSED int x, G_GNUC_UNUSED int y, GtkSelectionData *selection,
	G_GNUC_UNUSED unsigned int info, unsigned int t, G_GNUC_UNUSED void *data)
{
	// GtkTreeDragDest isn't supported
	g_signal_stop_emission_by_name(widget, "drag-data-received");

	char **uris = gtk_selection_data_get_uris(selection);
	if (!uris) {
		gtk_drag_finish(context, false, false, t);
		return;
	}

	GSList *ud_list = NULL;
	GPtrArray *warnings = g_ptr_array_new_with_free_func(g_free);

	for (int i = 0; uris[i]; i++) {
		GFile *file = g_file_new_for_uri(uris[i]);
		enum hash_func_e hint_id = HASH_FUNC_INVALID;
		if (check_file_type_match(file, &hint_id))
			ud_list = check_file_load(ud_list, file, hint_id, warnings);
		else
			ud_list = g_slist_prepend(ud_list, uri_digest_new(g_strdup(uris[i]), NULL));
		g_object_unref(file);
	}

	ud_list = g_slist_reverse(ud_list);
	gui_add_ud_list(ud_list, GUI_VIEW_FILE_LIST, warnings);

	uri_digest_list_free_full(ud_list);
	g_strfreev(uris);
	g_ptr_array_free(warnings, true);

	gtk_drag_finish(context, true, false, t);
}

static void on_action_win_search(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	gtk_toggle_button_set_active(gui.togglebutton_search, true);
	gtk_widget_grab_focus(GTK_WIDGET(gui.searchentry));
}

static void on_treeview_start_interactive_search(G_GNUC_UNUSED GtkTreeView *treeview,
	G_GNUC_UNUSED void *data)
{
	gtk_toggle_button_set_active(gui.togglebutton_search, true);
	gtk_widget_grab_focus(GTK_WIDGET(gui.searchentry));
}

static void on_menuitem_treeview_copy_activate(G_GNUC_UNUSED GtkMenuItem *menuitem,
	struct hash_func_s *func)
{
	char *digest = list_get_selected_digest(func->id);
	if (!digest)
		return;

	gtk_clipboard_set_text(gtk_clipboard_get(GDK_NONE), digest, -1);

	g_free(digest);
}

static void on_togglebutton_filter_toggled(GtkToggleButton *button, G_GNUC_UNUSED void *data)
{
	if (!gtk_toggle_button_get_active(button))
		return;

	if (button == gui.togglebutton_filter_pending)
		list_set_filter(LIST_FILTER_PENDING);
	else if (button == gui.togglebutton_filter_match)
		list_set_filter(LIST_FILTER_MATCH);
	else if (button == gui.togglebutton_filter_mismatch)
		list_set_filter(LIST_FILTER_MISMATCH);
	else if (button == gui.togglebutton_filter_error)
		list_set_filter(LIST_FILTER_ERROR);
	else
		list_set_filter(LIST_FILTER_ALL);
}

static void on_togglebutton_search_toggled(GtkToggleButton *button, G_GNUC_UNUSED void *data)
{
	if (gtk_toggle_button_get_active(button))
		gtk_widget_grab_focus(GTK_WIDGET(gui.searchentry));
	else
		gtk_entry_set_text(GTK_ENTRY(gui.searchentry), "");
}

static void on_searchentry_stop_search(G_GNUC_UNUSED GtkSearchEntry *entry, G_GNUC_UNUSED void *data)
{
	gtk_toggle_button_set_active(gui.togglebutton_search, false);
}

static void on_action_win_hash(G_GNUC_UNUSED GSimpleAction *action, G_GNUC_UNUSED GVariant *param,
	G_GNUC_UNUSED void *data)
{
	if (gui.view == GUI_VIEW_FILE)
		gui_clear_digests();

	gui_start_hash();
}

static void on_button_hash_clicked(G_GNUC_UNUSED GtkButton *button, struct hash_func_s *func)
{
	g_assert(gui.view == GUI_VIEW_FILE);

	// Single-function hash, keep the other digests
	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		if (i == func->id)
			gtk_entry_set_text(gui.hash_widgets[i].entry_file, "");
		else
			hash.funcs[i].enabled = false;
	}

	gui_check_digests();
	gui_start_hash();
}

static void on_entry_check_insert_text(GtkEditable *editable, char *new_text,
	G_GNUC_UNUSED int new_text_length, int *position, G_GNUC_UNUSED void *data)
{
	const size_t len = strlen(new_text);
	char *filtered = gtkhash_filter_digest_chars(new_text, len);

	if (strlen(filtered) == len) {
		g_free(filtered);
		return;
	}

	gtk_editable_insert_text(editable, filtered, -1, position);

	g_free(filtered);

	g_signal_stop_emission_by_name(editable, "insert-text");
}

static void on_entry_check_icon_press(GtkEntry *entry,
	GtkEntryIconPosition pos, GdkEventButton *event)
{
	if (pos != GTK_ENTRY_ICON_PRIMARY)
		return;
	if (event->type != GDK_BUTTON_PRESS)
		return;
	if (event->button != 1)
		return;

	gtk_entry_set_text(entry, "");
	gtk_editable_paste_clipboard(GTK_EDITABLE(entry));
}

static void on_togglebutton_hmac_file_toggled(void)
{
	g_assert(gui.view == GUI_VIEW_FILE);

	bool active = gtk_toggle_button_get_active(gui.togglebutton_hmac_file);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.entry_hmac_file), active);

	gui_clear_digests();

	gui_update_hash_func_labels(active);
}

static void on_togglebutton_hmac_text_toggled(void)
{
	g_assert(gui.view == GUI_VIEW_TEXT);

	bool active = gtk_toggle_button_get_active(gui.togglebutton_hmac_text);
	gtk_widget_set_sensitive(GTK_WIDGET(gui.entry_hmac_text), active);

	hash_string();

	gui_update_hash_func_labels(active);
}

static void on_menuitem_show_hmac_key_toggled(GtkCheckMenuItem *item,
	GtkEntry *entry)
{
	const bool active = gtk_check_menu_item_get_active(item);

	gtk_entry_set_visibility(entry, active);
}

static void on_entry_hmac_populate_popup(GtkEntry *entry, GtkMenu *menu)
{
	GtkWidget *item;

	// Add separator
	item = gtk_separator_menu_item_new();
	gtk_widget_set_visible(item, true);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);

	item = gtk_check_menu_item_new_with_mnemonic(_("_Show HMAC Key"));
	// Add checkbutton
	gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item),
		gtk_entry_get_visibility(entry));
	gtk_widget_set_visible(item, true);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
	g_signal_connect(item, "toggled",
		G_CALLBACK(on_menuitem_show_hmac_key_toggled), entry);
}

static gboolean on_prefs_window_key_pressed(G_GNUC_UNUSED GtkEventControllerKey *controller,
	unsigned int keyval, G_GNUC_UNUSED unsigned int keycode, GdkModifierType state,
	G_GNUC_UNUSED void *data)
{
	if ((keyval == GDK_KEY_Escape) && ((state & gtk_accelerator_get_default_mod_mask()) == 0)) {
		gtk_window_close(gui.prefs.window);
		return GDK_EVENT_STOP;
	}

	return GDK_EVENT_PROPAGATE;
}

static void on_prefs_combobox_format_changed(G_GNUC_UNUSED GtkComboBox *widget,
	G_GNUC_UNUSED void *data)
{
	gui_clear_all_digests();

	if (gui.view == GUI_VIEW_TEXT)
		hash_string();
	else
		gui_check_digests();
}

static void callbacks_init_app_actions(GtkApplication *app)
{
	static const GActionEntry entries[] = {
		{ .name = "quit",  .activate = on_action_app_quit },
		{ .name = "prefs", .activate = on_action_app_prefs },
		{ .name = "about", .activate = on_action_app_about },
	};
	g_action_map_add_action_entries(G_ACTION_MAP(app), entries, G_N_ELEMENTS(entries), NULL);

	gtk_application_set_accels_for_action(app, "app.quit", (const char *[]){ "<Primary>q", NULL });
	gtk_application_set_accels_for_action(app, "app.prefs", (const char *[]){ "<Primary>comma", NULL });
}

static void callbacks_init_win_actions(GtkApplication *app, GtkApplicationWindow *win)
{
	static const GActionEntry entries[] = {
		{ .name = "close",       .activate = on_action_win_close },
		{ .name = "view-next",   .activate = on_action_win_view_next },
		{ .name = "view-prev",   .activate = on_action_win_view_prev },
		{ .name = "menu",        .activate = on_action_win_menu },
		{ .name = "open",        .activate = on_action_win_open },
		{ .name = "save-as",     .activate = on_action_win_save_as },
		{ .name = "select-file", .activate = on_action_win_select_file },
		{ .name = "add",         .activate = on_action_win_add },
		{ .name = "remove",      .activate = on_action_win_remove },
		{ .name = "clear",       .activate = on_action_win_clear },
		{ .name = "search",      .activate = on_action_win_search },
		{ .name = "hash",        .activate = on_action_win_hash },
		{ .name = "stop",        .activate = on_action_win_stop },
	};
	g_action_map_add_action_entries(G_ACTION_MAP(win), entries, G_N_ELEMENTS(entries), NULL);

	gtk_application_set_accels_for_action(app, "win.close", (const char *[]){ "<Primary>w", NULL });
	gtk_application_set_accels_for_action(app, "win.view-next", (const char *[]){ "<Primary>Page_Down", NULL });
	gtk_application_set_accels_for_action(app, "win.view-prev", (const char *[]){ "<Primary>Page_Up", NULL });
	gtk_application_set_accels_for_action(app, "win.menu", (const char *[]){ "F10", NULL });
	gtk_application_set_accels_for_action(app, "win.open", (const char *[]){ "<Primary>o", NULL });
	gtk_application_set_accels_for_action(app, "win.save-as", (const char *[]){ "<Primary>s", "<Primary><Shift>s", NULL });
	gtk_application_set_accels_for_action(app, "win.remove", (const char *[]){ "Delete", "KP_Delete", NULL });
	gtk_application_set_accels_for_action(app, "win.search", (const char *[]){ "<Primary>f", NULL });
	gtk_application_set_accels_for_action(app, "win.hash", (const char *[]){ "F5", "<Primary>r", NULL });
	gtk_application_set_accels_for_action(app, "win.stop", (const char *[]){ "Escape", NULL });

	gui.action_win_view_next = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "view-next"));
	gui.action_win_view_prev = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "view-prev"));
	gui.action_win_open = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "open"));
	gui.action_win_save_as = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "save-as"));
	gui.action_win_select_file = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "select-file"));
	gui.action_win_add = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "add"));
	gui.action_win_remove = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "remove"));
	gui.action_win_clear = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "clear"));
	gui.action_win_hash = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "hash"));
	gui.action_win_stop = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(win), "stop"));

	g_object_bind_property(gui.togglebutton_view_file_list, "active",
		g_action_map_lookup_action(G_ACTION_MAP(win), "search"), "enabled", G_BINDING_SYNC_CREATE);
}

void callbacks_actions_init(void)
{
	callbacks_init_app_actions(gui.application);
	callbacks_init_win_actions(gui.application, gui.window);
}

void callbacks_init(void)
{
#define CON(OBJ, SIG, CB) \
	g_signal_connect(G_OBJECT(OBJ), SIG, G_CALLBACK(CB), NULL)

	CON(gui.application,                   "activate",                 on_application_activate);
	CON(gui.window,                        "delete-event",             on_window_delete_event);
	CON(gui.togglebutton_view_file,        "toggled",                  on_togglebutton_view_toggled);
	CON(gui.togglebutton_view_file_list,   "toggled",                  on_togglebutton_view_toggled);
	CON(gui.togglebutton_view_text,        "toggled",                  on_togglebutton_view_toggled);
	CON(gui.chooser.button,                "drag-data-received",       on_chooser_button_drag_data_received);
	CON(gui.entry_text,                    "changed",                  hash_string);
	CON(gui.togglebutton_hmac_file,        "toggled",                  on_togglebutton_hmac_file_toggled);
	CON(gui.togglebutton_hmac_text,        "toggled",                  on_togglebutton_hmac_text_toggled);
	CON(gui.entry_hmac_file,               "populate-popup",           on_entry_hmac_populate_popup);
	CON(gui.entry_hmac_text,               "populate-popup",           on_entry_hmac_populate_popup);
	CON(gui.entry_hmac_file,               "changed",                  gui_clear_digests);
	CON(gui.entry_hmac_text,               "changed",                  hash_string);
	CON(gui.entry_check_file,              "insert-text",              on_entry_check_insert_text);
	CON(gui.entry_check_file,              "changed",                  gui_check_digests);
	CON(gui.entry_check_file,              "icon-press",               on_entry_check_icon_press);
	CON(gui.entry_check_text,              "insert-text",              on_entry_check_insert_text);
	CON(gui.entry_check_text,              "changed",                  gui_check_digests);
	CON(gui.entry_check_text,              "icon-press",               on_entry_check_icon_press);
	CON(gui.liststore,                     "row-inserted",             list_update_status);
	CON(gui.liststore,                     "row-changed",              list_update_status);
	CON(gui.liststore,                     "row-deleted",              list_update_status);
	CON(gui.treeselection,                 "changed",                  on_treeselection_changed);
	CON(gui.treeview,                      "popup-menu",               on_treeview_popup_menu);
	CON(gui.treeview,                      "button-press-event",       on_treeview_button_press_event);
	CON(gui.treeview,                      "query-tooltip",            on_treeview_query_tooltip);
	CON(gui.treeview,                      "drag-data-received",       on_treeview_drag_data_received);
	CON(gui.treeview,                      "start-interactive-search", on_treeview_start_interactive_search);
	CON(gui.searchentry,                   "search-changed",           list_refilter);
	CON(gui.searchentry,                   "stop-search",              on_searchentry_stop_search);
	CON(gui.togglebutton_filter_all,       "toggled",                  on_togglebutton_filter_toggled);
	CON(gui.togglebutton_filter_pending,   "toggled",                  on_togglebutton_filter_toggled);
	CON(gui.togglebutton_filter_match,     "toggled",                  on_togglebutton_filter_toggled);
	CON(gui.togglebutton_filter_mismatch,  "toggled",                  on_togglebutton_filter_toggled);
	CON(gui.togglebutton_filter_error,     "toggled",                  on_togglebutton_filter_toggled);
	CON(gui.togglebutton_search,           "toggled",                  on_togglebutton_search_toggled);
	CON(gui.prefs.window,                  "delete-event",             gtk_widget_hide_on_delete);
	CON(gui.prefs.eventcontrollerkey,      "key-pressed",              on_prefs_window_key_pressed);
	CON(gui.prefs.togglebutton_show_hmac,  "toggled",                  gui_update);
	CON(gui.prefs.combobox_format,         "changed",                  on_prefs_combobox_format_changed);

	for (int i = 0; i < HASH_FUNCS_N; i++) {
		if (!hash.funcs[i].supported)
			continue;

		CON(gui.hash_widgets[i].button, "toggled", gui_update);
		g_signal_connect(gui.hash_widgets[i].label_file, "clicked",
			G_CALLBACK(on_button_hash_clicked), &hash.funcs[i]);
		g_signal_connect(gui.hash_widgets[i].menuitem_treeview_copy, "activate",
			G_CALLBACK(on_menuitem_treeview_copy_activate), &hash.funcs[i]);
	}

#undef CON
}
