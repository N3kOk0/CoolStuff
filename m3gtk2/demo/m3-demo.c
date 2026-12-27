/*
 * m3-demo.c - Material 3 widget gallery for GTK2
 *
 * Usage: m3-demo [--screenshot FILE] [--dark]
 */

#include "m3/m3.h"

#include <string.h>

#define ui_button(...)        GTK_WIDGET (m3_button_new (__VA_ARGS__))
#define ui_button_icon(...)   GTK_WIDGET (m3_button_new_with_icon (__VA_ARGS__))
#define ui_icon_button(...)   GTK_WIDGET (m3_icon_button_new (__VA_ARGS__))
#define ui_fab(...)           GTK_WIDGET (m3_fab_new (__VA_ARGS__))
#define ui_fab_extended(...)  GTK_WIDGET (m3_fab_new_extended (__VA_ARGS__))

static M3Theme    *theme;
static GtkWidget  *main_window;
static GtkWidget  *content_scroller;
static gboolean capture_root = FALSE;
static M3Snackbar *snackbar;
static GtkWidget  *progress_linear;
static GtkWidget  *progress_circular;

static const gchar *seeds[] = {
  "#6750A4",  /* baseline purple */
  "#006A6A",  /* teal            */
  "#8F4C38",  /* terracotta      */
  "#4A5C92",  /* indigo          */
  "#7D5260"   /* rose            */
};
static gint seed_index = 0;

/* ---------------------------------------------------------------------- */

static GtkWidget *
make_label (const gchar *text, M3TypeStyle style, M3ColorRole role)
{
  GtkWidget *label = gtk_label_new (text);
  GdkColor color = m3_theme_gdk_color (theme, role);

  gtk_misc_set_alignment (GTK_MISC (label), 0.0, 0.5);
  gtk_widget_modify_font (label, m3_theme_font (theme, style));
  gtk_widget_modify_fg (label, GTK_STATE_NORMAL, &color);
  gtk_widget_modify_fg (label, GTK_STATE_PRELIGHT, &color);

  return label;
}

static GtkWidget *
make_row (gint spacing)
{
  GtkWidget *box = gtk_hbox_new (FALSE, spacing);
  return box;
}

static GtkWidget *
make_column (gint spacing)
{
  return gtk_vbox_new (FALSE, spacing);
}

static GtkWidget *
align_left (GtkWidget *widget)
{
  GtkWidget *alignment = gtk_alignment_new (0.0, 0.5, 0.0, 0.0);
  gtk_container_add (GTK_CONTAINER (alignment), widget);
  return alignment;
}

static void
pack_row (GtkWidget *row, GtkWidget *widget)
{
  gtk_box_pack_start (GTK_BOX (row), widget, FALSE, FALSE, 0);
}

static GtkWidget *
make_section (const gchar *title, GtkWidget *content)
{
  GtkWidget *box = make_column (12);

  gtk_box_pack_start (GTK_BOX (box), make_label (title, M3_TYPE_TITLE_LARGE,
                                                 M3_COLOR_ON_SURFACE),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (box), content, FALSE, FALSE, 0);

  return box;
}

static GtkWidget *
make_card (const gchar *title, const gchar *body, M3CardVariant variant,
           const gchar *action)
{
  M3Card *card = m3_card_new ();
  GtkWidget *box = make_column (8);
  GtkWidget *button;

  m3_card_set_variant (card, variant);
  m3_card_set_padding (card, 16);

  gtk_box_pack_start (GTK_BOX (box), make_label (title, M3_TYPE_TITLE_MEDIUM,
                                                 M3_COLOR_ON_SURFACE),
                      FALSE, FALSE, 0);

  {
    GtkWidget *label = make_label (body, M3_TYPE_BODY_MEDIUM,
                                   M3_COLOR_ON_SURFACE_VARIANT);
    gtk_label_set_line_wrap (GTK_LABEL (label), TRUE);
    gtk_label_set_max_width_chars (GTK_LABEL (label), 26);
    gtk_widget_set_size_request (label, 220, -1);
    gtk_box_pack_start (GTK_BOX (box), label, FALSE, FALSE, 0);
  }

  button = ui_button (action);
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_TEXT);
  m3_button_set_compact (M3_BUTTON (button), TRUE);
  gtk_box_pack_start (GTK_BOX (box), align_left (button), FALSE, FALSE, 4);

  gtk_container_add (GTK_CONTAINER (card), box);
  gtk_widget_set_size_request (GTK_WIDGET (card), 260, -1);

  return GTK_WIDGET (card);
}

/* ---------------------------------------------------------------------- */

static void
apply_theme (void)
{
  GList *toplevels, *l;

  m3_theme_apply_gtk (theme);

  toplevels = gtk_window_list_toplevels ();
  for (l = toplevels; l != NULL; l = l->next)
    gtk_widget_queue_draw (GTK_WIDGET (l->data));
  g_list_free (toplevels);
}

static void
on_toggle_scheme (GtkWidget *widget, gpointer data)
{
  m3_theme_toggle_scheme (theme);
  apply_theme ();
}

static void
on_next_seed (GtkWidget *widget, gpointer data)
{
  seed_index = (seed_index + 1) % (gint) G_N_ELEMENTS (seeds);
  m3_theme_set_seed (theme, m3_color_hex (seeds[seed_index]));
  apply_theme ();
}

static void
on_show_dialog (GtkWidget *widget, gpointer data)
{
  M3Dialog *dialog = m3_dialog_new ("删除这条记录？",
                                    "删除后将无法恢复。该记录的所有副本也会被移除，"
                                    "包括已同步到其他设备的版本。");
  gint response;

  m3_dialog_set_icon (dialog, "gtk-dialog-warning");
  m3_dialog_add_action (dialog, "取消", GTK_RESPONSE_CANCEL);
  m3_dialog_set_primary_action (dialog, "删除");

  response = m3_dialog_run (dialog, GTK_WINDOW (main_window));

  if (response == GTK_RESPONSE_OK)
    m3_snackbar_show (snackbar, "记录已删除", "撤销", NULL, NULL);
  else
    m3_snackbar_show (snackbar, "操作已取消", NULL, NULL, NULL);

  gtk_widget_destroy (GTK_WIDGET (dialog));
}

static void
on_show_snackbar (GtkWidget *widget, gpointer data)
{
  m3_snackbar_show (snackbar, "已保存到草稿箱", "查看", NULL, NULL);
}

static gboolean
demo_show_snackbar_cb (gpointer data)
{
  on_show_snackbar (NULL, data);
  return FALSE;
}

static gboolean
demo_show_dialog_cb (gpointer data)
{
  on_show_dialog (NULL, data);
  return FALSE;
}

/* Progress animation ---------------------------------------------------- */

static gdouble progress_value = 0.35;

static gboolean
animate_progress (gpointer data)
{
  progress_value += 0.01;
  if (progress_value > 1.0)
    progress_value = 0.0;

  m3_progress_set_fraction (M3_PROGRESS (progress_linear), progress_value);
  m3_progress_set_fraction (M3_PROGRESS (progress_circular), progress_value);

  return TRUE;
}

/* ---------------------------------------------------------------------- */

static GtkWidget *
build_button_section (void)
{
  GtkWidget *box = make_column (12);
  GtkWidget *row1 = make_row (12);
  GtkWidget *row2 = make_row (12);
  GtkWidget *button;

  button = ui_button ("Filled");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_FILLED);
  pack_row (row1, button);

  button = ui_button ("Tonal");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_TONAL);
  pack_row (row1, button);

  button = ui_button ("Elevated");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_ELEVATED);
  pack_row (row1, button);

  button = ui_button ("Outlined");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_OUTLINED);
  pack_row (row1, button);

  button = ui_button ("Text");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_TEXT);
  pack_row (row1, button);

  button = ui_button_icon ("gtk-add", "新建");
  pack_row (row2, button);

  button = ui_button ("选中状态");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_OUTLINED);
  m3_button_set_toggle_mode (M3_BUTTON (button), TRUE);
  m3_button_set_active (M3_BUTTON (button), TRUE);
  pack_row (row2, button);

  button = ui_button ("Compact");
  m3_button_set_compact (M3_BUTTON (button), TRUE);
  pack_row (row2, button);

  button = ui_button ("Disabled");
  gtk_widget_set_sensitive (button, FALSE);
  pack_row (row2, button);

  gtk_box_pack_start (GTK_BOX (box), row1, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (box), row2, FALSE, FALSE, 0);

  return box;
}

static GtkWidget *
build_fab_section (void)
{
  GtkWidget *row = make_row (20);
  GtkWidget *icon_button;
  GtkWidget *fab;

  icon_button = ui_icon_button ("gtk-preferences");
  pack_row (row, icon_button);

  icon_button = ui_icon_button ("gtk-edit");
  m3_icon_button_set_variant (M3_ICON_BUTTON (icon_button), M3_ICON_BUTTON_FILLED);
  pack_row (row, icon_button);

  icon_button = ui_icon_button ("gtk-info");
  m3_icon_button_set_variant (M3_ICON_BUTTON (icon_button), M3_ICON_BUTTON_TONAL);
  pack_row (row, icon_button);

  icon_button = ui_icon_button ("gtk-refresh");
  m3_icon_button_set_variant (M3_ICON_BUTTON (icon_button), M3_ICON_BUTTON_OUTLINED);
  pack_row (row, icon_button);

  fab = ui_fab ("gtk-add");
  m3_fab_set_size (M3_FAB (fab), M3_FAB_SMALL);
  pack_row (row, fab);

  fab = ui_fab ("gtk-edit");
  pack_row (row, fab);

  fab = ui_fab_extended ("gtk-media-play", "开始演示");
  m3_fab_set_variant (M3_FAB (fab), M3_FAB_SECONDARY);
  pack_row (row, fab);

  return row;
}

static GtkWidget *
build_chip_section (void)
{
  GtkWidget *row = make_row (10);
  M3Chip *chip;

  chip = m3_chip_new ("附近");
  m3_chip_set_icon (chip, "gtk-search");
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  chip = m3_chip_new ("已归档");
  m3_chip_set_variant (chip, M3_CHIP_FILTER);
  m3_chip_set_selected (chip, TRUE);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  chip = m3_chip_new ("未读");
  m3_chip_set_variant (chip, M3_CHIP_FILTER);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  chip = m3_chip_new ("标签：设计");
  m3_chip_set_variant (chip, M3_CHIP_INPUT);
  m3_chip_set_removable (chip, TRUE);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  chip = m3_chip_new ("Alice");
  m3_chip_set_avatar_text (chip, "A");
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  chip = m3_chip_new ("建议");
  m3_chip_set_variant (chip, M3_CHIP_SUGGESTION);
  m3_chip_set_elevated (chip, TRUE);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (chip), FALSE, FALSE, 0);

  return row;
}

static GtkWidget *
build_card_section (void)
{
  GtkWidget *row = make_row (16);

  gtk_box_pack_start (GTK_BOX (row),
                      make_card ("Elevated", "带阴影的卡片，适合承载独立、需要强调的内容块。",
                                 M3_CARD_ELEVATED, "打开"),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (row),
                      make_card ("Filled", "填充卡片用最浅的容器色，适合信息密度较高的列表。",
                                 M3_CARD_FILLED, "查看"),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (row),
                      make_card ("Outlined", "描边卡片最克制，适合与其他元素并排展示。",
                                 M3_CARD_OUTLINED, "详情"),
                      FALSE, FALSE, 0);

  return row;
}

static GtkWidget *
build_entry_section (void)
{
  GtkWidget *grid = gtk_table_new (2, 2, TRUE);
  M3Entry *entry;

  entry = m3_entry_new ("姓名");
  m3_entry_set_supporting_text (entry, "请输入真实姓名");
  m3_entry_set_leading_icon (entry, "gtk-info");
  gtk_table_attach_defaults (GTK_TABLE (grid), GTK_WIDGET (entry), 0, 1, 0, 1);

  entry = m3_entry_new ("邮箱");
  m3_entry_set_variant (entry, M3_ENTRY_OUTLINED);
  m3_entry_set_text (entry, "hello@example.com");
  gtk_table_attach_defaults (GTK_TABLE (grid), GTK_WIDGET (entry), 1, 2, 0, 1);

  entry = m3_entry_new ("密码");
  m3_entry_set_variant (entry, M3_ENTRY_OUTLINED);
  m3_entry_set_password (entry, TRUE);
  m3_entry_set_text (entry, "secret123");
  gtk_table_attach_defaults (GTK_TABLE (grid), GTK_WIDGET (entry), 0, 1, 1, 2);

  entry = m3_entry_new ("项目代号");
  m3_entry_set_text (entry, "M3");
  m3_entry_set_error (entry, TRUE);
  m3_entry_set_supporting_text (entry, "代号已存在，请换一个");
  m3_entry_set_max_length (entry, 12);
  m3_entry_set_show_counter (entry, TRUE);
  gtk_table_attach_defaults (GTK_TABLE (grid), GTK_WIDGET (entry), 1, 2, 1, 2);

  gtk_widget_set_size_request (grid, 944, -1);
  gtk_table_set_row_spacing (GTK_TABLE (grid), 0, 16);
  gtk_table_set_col_spacing (GTK_TABLE (grid), 0, 24);

  return grid;
}

static GtkWidget *
build_controls_section (void)
{
  GtkWidget *row = make_row (32);
  GtkWidget *col1 = make_column (4);
  GtkWidget *col2 = make_column (4);
  M3Switch *sw;
  M3Checkbox *check;
  M3Radio *r1, *r2, *r3;

  sw = m3_switch_new ();
  m3_switch_set_active (sw, TRUE);
  gtk_box_pack_start (GTK_BOX (col1), GTK_WIDGET (sw), FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (col1), make_label ("开关", M3_TYPE_BODY_MEDIUM,
                                                   M3_COLOR_ON_SURFACE_VARIANT),
                      FALSE, FALSE, 0);

  check = m3_checkbox_new ("接收更新通知");
  m3_checkbox_set_active (check, TRUE);
  gtk_box_pack_start (GTK_BOX (col1), GTK_WIDGET (check), FALSE, FALSE, 0);

  check = m3_checkbox_new ("部分选中");
  m3_checkbox_set_indeterminate (check, TRUE);
  gtk_box_pack_start (GTK_BOX (col1), GTK_WIDGET (check), FALSE, FALSE, 0);

  r1 = m3_radio_new ("每天");
  m3_radio_set_active (r1, TRUE);
  r2 = m3_radio_new ("每周");
  r3 = m3_radio_new ("每月");
  m3_radio_set_group (r2, r1);
  m3_radio_set_group (r3, r1);

  gtk_box_pack_start (GTK_BOX (col2), GTK_WIDGET (r1), FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (col2), GTK_WIDGET (r2), FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (col2), GTK_WIDGET (r3), FALSE, FALSE, 0);

  gtk_box_pack_start (GTK_BOX (row), col1, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (row), gtk_hbox_new (FALSE, 0), FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (row), col2, FALSE, FALSE, 0);

  return row;
}

static GtkWidget *
build_slider_section (void)
{
  GtkWidget *row = make_row (32);
  M3Slider *slider;

  slider = m3_slider_new (0, 100);
  m3_slider_set_value (slider, 65);
  m3_slider_set_show_value (slider, TRUE);
  gtk_widget_set_size_request (GTK_WIDGET (slider), 260, 44);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (slider), FALSE, FALSE, 0);

  slider = m3_slider_new (0, 100);
  m3_slider_set_value (slider, 40);
  m3_slider_set_discrete (slider, 20);
  gtk_widget_set_size_request (GTK_WIDGET (slider), 260, 44);
  gtk_box_pack_start (GTK_BOX (row), GTK_WIDGET (slider), FALSE, FALSE, 0);

  return row;
}

static GtkWidget *
build_progress_section (void)
{
  GtkWidget *row = make_row (32);
  GtkWidget *col = make_column (16);

  progress_linear = GTK_WIDGET (m3_progress_new (M3_PROGRESS_LINEAR));
  m3_progress_set_fraction (M3_PROGRESS (progress_linear), 0.35);
  gtk_widget_set_size_request (progress_linear, 240, 4);
  gtk_box_pack_start (GTK_BOX (col), progress_linear, FALSE, FALSE, 0);

  {
    GtkWidget *indeterminate = GTK_WIDGET (m3_progress_new (M3_PROGRESS_LINEAR));
    m3_progress_set_indeterminate (M3_PROGRESS (indeterminate), TRUE);
    gtk_widget_set_size_request (indeterminate, 240, 4);
    gtk_box_pack_start (GTK_BOX (col), indeterminate, FALSE, FALSE, 0);
  }

  progress_circular = GTK_WIDGET (m3_progress_new (M3_PROGRESS_CIRCULAR));
  m3_progress_set_fraction (M3_PROGRESS (progress_circular), 0.35);
  gtk_box_pack_start (GTK_BOX (row), progress_circular, FALSE, FALSE, 0);

  {
    GtkWidget *spinner = GTK_WIDGET (m3_progress_new (M3_PROGRESS_CIRCULAR));
    m3_progress_set_indeterminate (M3_PROGRESS (spinner), TRUE);
    gtk_box_pack_start (GTK_BOX (row), spinner, FALSE, FALSE, 0);
  }

  gtk_box_pack_start (GTK_BOX (row), col, FALSE, FALSE, 0);
  return row;
}

static GtkWidget *
build_tabs_list_section (void)
{
  GtkWidget *col = make_column (8);
  GtkWidget *tabs = GTK_WIDGET (m3_tabs_new ());
  M3List *list = m3_list_new ();
  M3ListItem *item;

  m3_tabs_append (M3_TABS (tabs), "全部");
  m3_tabs_append (M3_TABS (tabs), "未读");
  m3_tabs_append (M3_TABS (tabs), "已归档");
  m3_tabs_append (M3_TABS (tabs), "回收站");
  m3_tabs_set_active (M3_TABS (tabs), 0);
  gtk_widget_set_size_request (tabs, 380, 48);

  item = m3_list_item_new ("周会纪要", "10 分钟前 · 产品组");
  m3_list_item_set_leading_icon (item, "gtk-info");
  m3_list_item_set_trailing_text (item, "12:30");
  m3_list_add (list, GTK_WIDGET (item));

  item = m3_list_item_new ("设计评审", "1 小时前 · 设计组");
  m3_list_item_set_avatar_text (item, "李");
  m3_list_item_set_trailing_icon (item, "gtk-go-forward");
  m3_list_add (list, GTK_WIDGET (item));

  item = m3_list_item_new ("构建失败", "昨天 · CI");
  m3_list_item_set_leading_icon (item, "gtk-dialog-error");
  m3_list_item_set_trailing_text (item, "3 次");
  m3_list_add (list, GTK_WIDGET (item));

  gtk_box_pack_start (GTK_BOX (col), tabs, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (col), GTK_WIDGET (list), FALSE, FALSE, 0);

  return col;
}

static GtkWidget *
build_feedback_section (void)
{
  GtkWidget *row = make_row (12);
  GtkWidget *button;

  button = ui_button ("打开对话框");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_TONAL);
  g_signal_connect (button, "clicked", G_CALLBACK (on_show_dialog), NULL);
  pack_row (row, button);

  button = ui_button ("显示 Snackbar");
  m3_button_set_variant (M3_BUTTON (button), M3_BUTTON_OUTLINED);
  g_signal_connect (button, "clicked", G_CALLBACK (on_show_snackbar), NULL);
  pack_row (row, button);

  return row;
}

/* ---------------------------------------------------------------------- */

static GtkWidget *
build_content (void)
{
  GtkWidget *content = make_column (32);
  GtkWidget *scroller = gtk_scrolled_window_new (NULL, NULL);

  gtk_container_set_border_width (GTK_CONTAINER (content), 24);

  gtk_box_pack_start (GTK_BOX (content), make_section ("按钮 Buttons",
                                                       build_button_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("图标按钮与 FAB",
                                                       build_fab_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("筹码 Chips",
                                                       build_chip_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("卡片 Cards",
                                                       build_card_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("输入框 Text fields",
                                                       build_entry_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("选择控件 Selection",
                                                       build_controls_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("滑块 Slider",
                                                       build_slider_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("进度 Progress",
                                                       build_progress_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("标签页与列表 Tabs & List",
                                                       build_tabs_list_section ()),
                      FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (content), make_section ("反馈 Feedback",
                                                       build_feedback_section ()),
                      FALSE, FALSE, 0);

  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroller),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (scroller),
                                       GTK_SHADOW_NONE);
  gtk_scrolled_window_add_with_viewport (GTK_SCROLLED_WINDOW (scroller), content);

  /* the implicit viewport keeps a GTK_SHADOW_IN frame otherwise */
  {
    GtkWidget *viewport = gtk_bin_get_child (GTK_BIN (scroller));
    if (GTK_IS_VIEWPORT (viewport))
      gtk_viewport_set_shadow_type (GTK_VIEWPORT (viewport), GTK_SHADOW_NONE);
  }

  content_scroller = scroller;

  return scroller;
}

static gboolean
on_window_delete (GtkWidget *widget, GdkEvent *event, gpointer data)
{
  gtk_main_quit ();
  return FALSE;
}

static gboolean
capture_screenshot (gpointer data)
{
  const gchar *path = data;
  GdkDrawable *drawable = GDK_DRAWABLE (main_window->window);
  GdkPixbuf *pixbuf;
  gint w = main_window->allocation.width;
  gint h = main_window->allocation.height;

  if (capture_root) {
    drawable = gdk_get_default_root_window ();
    gdk_drawable_get_size (drawable, &w, &h);
  }
  GError *error = NULL;

  if (!drawable)
    return FALSE;

  pixbuf = gdk_pixbuf_get_from_drawable (NULL, drawable, NULL, 0, 0, 0, 0, w, h);

  if (pixbuf) {
    if (!gdk_pixbuf_save (pixbuf, path, "png", &error, NULL)) {
      g_printerr ("screenshot failed: %s\n", error->message);
      g_error_free (error);
    }
    g_object_unref (pixbuf);
  } else {
    g_printerr ("screenshot: no pixbuf\n");
  }

  gtk_main_quit ();
  return FALSE;
}

int
main (int argc, char **argv)
{
  gchar *screenshot = NULL;
  gboolean dark = FALSE;
  gboolean show_dialog = FALSE;
  gboolean show_snackbar = FALSE;
  gdouble scroll_to = 0.0;
  gint window_height = 860;
  GtkWidget *root;
  GtkWidget *body;
  GtkWidget *rail;
  GtkWidget *app_bar;
  GtkWidget *nav_bar;
  GtkWidget *theme_button;
  GtkWidget *seed_button;
  GtkWidget *fab;

  for (gint i = 1; i < argc; i++) {
    if (g_str_has_prefix (argv[i], "--screenshot="))
      screenshot = argv[i] + strlen ("--screenshot=");
    else if (g_strcmp0 (argv[i], "--dark") == 0)
      dark = TRUE;
    else if (g_strcmp0 (argv[i], "--dialog") == 0)
      show_dialog = TRUE;
    else if (g_strcmp0 (argv[i], "--root") == 0)
      capture_root = TRUE;
    else if (g_strcmp0 (argv[i], "--snackbar") == 0)
      show_snackbar = TRUE;
    else if (g_str_has_prefix (argv[i], "--height="))
      window_height = atoi (argv[i] + strlen ("--height="));
    else if (g_str_has_prefix (argv[i], "--scroll="))
      scroll_to = g_ascii_strtod (argv[i] + strlen ("--scroll="), NULL);
  }

  gtk_init (&argc, &argv);
  m3_init ();

  theme = m3_theme_get_default ();

  if (dark)
    m3_theme_set_scheme (theme, M3_SCHEME_DARK);

  /* the gtkrc for the initial scheme has to be applied before widgets exist */
  apply_theme ();

  main_window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title (GTK_WINDOW (main_window), "Material 3 · GTK2");
  gtk_window_set_default_size (GTK_WINDOW (main_window), 1120, window_height);
  g_signal_connect (main_window, "delete-event", G_CALLBACK (on_window_delete), NULL);

  snackbar = m3_snackbar_new (main_window);

  root = gtk_vbox_new (FALSE, 0);
  gtk_container_add (GTK_CONTAINER (main_window), root);

  app_bar = GTK_WIDGET (m3_app_bar_new ("Material 3 组件库"));
  m3_app_bar_set_leading_icon (M3_APP_BAR (app_bar), "gtk-open");

  theme_button = GTK_WIDGET (ui_icon_button ("gtk-preferences"));
  m3_icon_button_set_variant (M3_ICON_BUTTON (theme_button),
                              M3_ICON_BUTTON_STANDARD);
  g_signal_connect (theme_button, "clicked", G_CALLBACK (on_toggle_scheme), NULL);
  m3_app_bar_pack_end (M3_APP_BAR (app_bar), theme_button);

  seed_button = GTK_WIDGET (ui_icon_button ("gtk-select-color"));
  g_signal_connect (seed_button, "clicked", G_CALLBACK (on_next_seed), NULL);
  m3_app_bar_pack_end (M3_APP_BAR (app_bar), seed_button);

  gtk_box_pack_start (GTK_BOX (root), app_bar, FALSE, FALSE, 0);

  body = gtk_hbox_new (FALSE, 0);
  gtk_box_pack_start (GTK_BOX (root), body, TRUE, TRUE, 0);

  rail = GTK_WIDGET (m3_nav_rail_new ());
  m3_nav_rail_add_item (M3_NAV_RAIL (rail), "gtk-home", "首页");
  m3_nav_rail_add_item (M3_NAV_RAIL (rail), "gtk-search", "搜索");
  m3_nav_rail_add_item (M3_NAV_RAIL (rail), "gtk-preferences", "设置");
  m3_nav_rail_add_item (M3_NAV_RAIL (rail), "gtk-about", "关于");
  m3_nav_rail_set_active (M3_NAV_RAIL (rail), 0);

  fab = ui_fab ("gtk-add");
  m3_fab_set_size (M3_FAB (fab), M3_FAB_REGULAR);
  m3_nav_rail_set_fab (M3_NAV_RAIL (rail), fab);

  gtk_box_pack_start (GTK_BOX (body), rail, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (body), build_content (), TRUE, TRUE, 0);

  nav_bar = GTK_WIDGET (m3_nav_bar_new ());
  m3_nav_bar_add_item (M3_NAV_BAR (nav_bar), "gtk-home", "工作台");
  m3_nav_bar_add_item (M3_NAV_BAR (nav_bar), "gtk-search", "发现");
  m3_nav_bar_add_item (M3_NAV_BAR (nav_bar), "gtk-about", "我的");
  m3_nav_bar_set_active (M3_NAV_BAR (nav_bar), 0);
  gtk_box_pack_start (GTK_BOX (root), nav_bar, FALSE, FALSE, 0);

  gtk_widget_show_all (main_window);

  g_timeout_add (300, animate_progress, NULL);

  if (scroll_to > 0.0 && content_scroller) {
    GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment (
                           GTK_SCROLLED_WINDOW (content_scroller));
    gtk_adjustment_set_value (adj, scroll_to *
                                   (adj->upper - adj->page_size));
  }

  if (show_snackbar)
    g_timeout_add (200, demo_show_snackbar_cb, NULL);

  if (show_dialog)
    g_timeout_add (200, demo_show_dialog_cb, NULL);

  if (screenshot) {
    g_timeout_add (1200, capture_screenshot, screenshot);
  }

  gtk_main ();

  return 0;
}
