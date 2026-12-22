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

#ifndef GTKHASH_GUI_H
#define GTKHASH_GUI_H

#include <stdbool.h>
#include <gtk/gtk.h>

#include "hash.h"
#include "uri-digest.h"
#include "hash/hash-func.h"

#define GUI_VIEWS_N (GUI_VIEW_TEXT + 1)
#define GUI_VIEW_IS_VALID(X) (((X) >= 0) && ((X) < GUI_VIEWS_N))
#define GUI_STATE_IS_VALID(X) (((X) >= 0) && ((X) <= GUI_STATE_BUSY))

#define GUI_ICON_CHECK_MATCH "object-select-symbolic"
#define GUI_ICON_CHECK_MISMATCH "window-close-symbolic"
#define GUI_ICON_FILE_ERROR "dialog-error-symbolic"
#define GUI_ICON_FILE_MISSING "dialog-warning-symbolic"

enum gui_view_e {
	GUI_VIEW_INVALID = -1,
	GUI_VIEW_FILE,
	GUI_VIEW_FILE_LIST,
	GUI_VIEW_TEXT,
};

enum gui_state_e {
	GUI_STATE_INVALID = -1,
	GUI_STATE_IDLE,
	GUI_STATE_BUSY,
};

extern struct gui_s {
	GtkApplication *application;
	GtkApplicationWindow *window;
	GSimpleAction *action_win_view_next, *action_win_view_prev;
	GSimpleAction *action_win_open, *action_win_save_as;
	GSimpleAction *action_win_select_file;
	GSimpleAction *action_win_add, *action_win_remove, *action_win_clear;
	GSimpleAction *action_win_hash, *action_win_stop;
	GtkBox *box_buttons;
	GtkMenuButton *menubutton;
	GtkToggleButton *togglebutton_view_file, *togglebutton_view_file_list, *togglebutton_view_text;
	GtkBox *vbox_single, *vbox_list;
	GtkBox *hbox_output, *vbox_outputlabels, *vbox_digests_file, *vbox_digests_text;
	GtkEntry *entry_text, *entry_check_file, *entry_check_text;
	GtkEntry *entry_hmac_file, *entry_hmac_text;
	GtkToggleButton *togglebutton_hmac_file, *togglebutton_hmac_text;
	GtkLabel *label_file, *label_text;
	GtkTreeView *treeview;
	GtkTreeSelection *treeselection;
	GtkListStore *liststore;
	GtkMenu *menu_treeview;
	GtkMenu *menu_treeview_copy;
	GtkMenuItem *menuitem_treeview_copy;
	GtkToggleButton *togglebutton_filter_all;
	GtkToggleButton *togglebutton_filter_pending;
	GtkToggleButton *togglebutton_filter_match;
	GtkToggleButton *togglebutton_filter_mismatch;
	GtkToggleButton *togglebutton_filter_error;
	GtkToggleButton *togglebutton_search;
	GtkSearchEntry *searchentry;
	GtkProgressBar *progressbar, *progressbar_list;
	GtkBox *box_messages;
	GtkButton *button_hash, *button_stop;
	struct {
		char *uri;
		GtkButton *button;
		GtkImage *image;
		GtkLabel *label;
	} chooser;
	struct {
		GtkWindow *window;
		GtkEventControllerKey *eventcontrollerkey;
		GtkGrid *grid;
		GtkToggleButton *togglebutton_show_hmac;
		GtkComboBox *combobox_format;
	} prefs;
	struct {
		GtkToggleButton *button;
		GtkModelButton *label_file;
		GtkLabel *label_text;
		GtkEntry *entry_file, *entry_text;
		GtkMenuItem *menuitem_treeview_copy;
	} hash_widgets[HASH_FUNCS_N];
	enum gui_view_e view;
	enum gui_state_e state;
} gui;

void gui_init(void);
void gui_chooser_set_file(GFile *file);
void gui_chooser_set_uri(const char *uri);
unsigned int gui_add_ud_list(GSList *ud_list, enum gui_view_e view, GPtrArray *warnings);
void gui_add_check(const char *check);
void gui_add_text(const char *text);
int gui_run(void);
void gui_deinit(void);
void gui_set_view(enum gui_view_e view);
void gui_set_digest_format(enum digest_format_e format);
enum digest_format_e gui_get_digest_format(void);
const uint8_t *gui_get_hmac_key(size_t *key_size);
void gui_action_win_hash_set_enabled(bool enabled);
void gui_enable_hash_func(enum hash_func_e id);
void gui_disable_hash_func(enum hash_func_e id);
void gui_update_hash_func_labels(bool hmac_enabled);
void gui_update_hash_funcs(void);
void gui_update(void);
void gui_clear_digests(void);
void gui_clear_all_digests(void);
void gui_check_digests(void);
void gui_set_state(enum gui_state_e state);
void gui_show_message(const char *message, GtkMessageType type);
void gui_show_messages(GPtrArray *messages, GtkMessageType type);
void gui_clear_messages(GtkMessageType type);
bool gui_is_maximised(void);
void gui_start_hash(void);
void gui_stop_hash(void);
void gui_add_file_chooser_filters(GtkFileChooser *chooser);

#endif
