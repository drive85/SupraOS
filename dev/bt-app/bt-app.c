/* supra-bluetooth-app — SupraOS bluetooth popup. Same layer-shell window,
 * size, margins and CSS as the wifi popup: black, 2px border, 12px mono,
 * invert on hover, click outside/Esc closes. */
#include <gtk/gtk.h>
#include <gtk-layer-shell.h>
#include <gdk/gdkkeysyms.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *win, *backdrop, *listbox, *scrolled;
static char last_snapshot[8192] = "";

/* ---------- small helpers ---------- */

static char *cmd_out(const char *cmd) {
  FILE *f = popen(cmd, "r");
  if (!f) return NULL;
  char buf[8192];
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  pclose(f);
  buf[n] = '\0';
  return strdup(buf);
}

static void esc_xml(const char *in, char *out, size_t outsz) {
  size_t o = 0;
  for (size_t i = 0; in[i] && o + 6 < outsz; i++) {
    if (in[i] == '&') o += snprintf(out + o, outsz - o, "&amp;");
    else if (in[i] == '<') o += snprintf(out + o, outsz - o, "&lt;");
    else if (in[i] == '>') o += snprintf(out + o, outsz - o, "&gt;");
    else out[o++] = in[i];
  }
  out[o] = '\0';
}

static int bt_powered(void) {
  char *o = cmd_out("bluetoothctl show 2>/dev/null");
  int on = o && strstr(o, "Powered: yes") != NULL;
  free(o);
  return on;
}

/* ---------- list ---------- */

static void clear_children(GtkWidget *box) {
  GList *l, *ch = gtk_container_get_children(GTK_CONTAINER(box));
  for (l = ch; l; l = l->next) gtk_container_remove(GTK_CONTAINER(box), GTK_WIDGET(l->data));
  g_list_free(ch);
}

static GtkWidget *make_row(const char *text, const char *action,
                           const char *mac, int connected) {
  char name[512], mk[1024];
  esc_xml(text, name, sizeof name);
  if (connected)
    snprintf(mk, sizeof mk, "%s <span color='#3a3a3a'>connected</span>", name);
  else
    snprintf(mk, sizeof mk, "%s", name);

  GtkWidget *row = gtk_list_box_row_new();
  GtkWidget *lbl = gtk_label_new(NULL);
  gtk_label_set_markup(GTK_LABEL(lbl), mk);
  gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
  gtk_widget_set_halign(lbl, GTK_ALIGN_FILL);
  gtk_container_add(GTK_CONTAINER(row), lbl);
  g_object_set_data_full(G_OBJECT(row), "action", strdup(action), free);
  if (mac) g_object_set_data_full(G_OBJECT(row), "mac", strdup(mac), free);
  g_object_set_data(G_OBJECT(row), "connected", GINT_TO_POINTER(connected));
  return row;
}

static gboolean refresh(gpointer d);

static void on_row_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer d) {
  (void)lb; (void)d;
  if (!row) return;
  const char *action = g_object_get_data(G_OBJECT(row), "action");
  const char *mac = g_object_get_data(G_OBJECT(row), "mac");
  if (!action) return;

  if (strcmp(action, "power-on") == 0) {
    system("bluetoothctl power on >/dev/null 2>&1");
    last_snapshot[0] = '\0';
  } else if (strcmp(action, "power-off") == 0) {
    system("bluetoothctl power off >/dev/null 2>&1");
    last_snapshot[0] = '\0';
  } else if (strcmp(action, "scan") == 0) {
    system("setsid bluetoothctl --timeout 10 scan on >/dev/null 2>&1 &");
    last_snapshot[0] = '\0';
  } else if (strcmp(action, "device") == 0 && mac) {
    char cmd[512];
    int connected = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "connected"));
    snprintf(cmd, sizeof cmd, "bluetoothctl %s %s >/dev/null 2>&1",
             connected ? "disconnect" : "connect", mac);
    system(cmd);
    gtk_main_quit();
    return;
  }
  refresh(NULL);
}

static gboolean refresh(gpointer d) {
  (void)d;
  int on = bt_powered();
  char *dev = on ? cmd_out("bluetoothctl devices 2>/dev/null") : NULL;
  char *con = on ? cmd_out("bluetoothctl devices Connected 2>/dev/null") : NULL;
  if (!dev) dev = strdup("");
  if (!con) con = strdup("");

  char snap[8192];
  snprintf(snap, sizeof snap, "p:%d|%s|%s", on, dev ? dev : "", con ? con : "");
  int same = strcmp(snap, last_snapshot) == 0;
  if (!same) snprintf(last_snapshot, sizeof last_snapshot, "%s", snap);
  if (same) { free(dev); free(con); return G_SOURCE_CONTINUE; }

  clear_children(listbox);
  int rows = 0;

  if (!on) {
    gtk_list_box_insert(GTK_LIST_BOX(listbox), make_row("Power On", "power-on", NULL, 0), -1);
    rows++;
  } else {
    char *save = NULL;
    for (char *line = strtok_r(dev, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
      if (strncmp(line, "Device ", 7) != 0) continue;
      char *mac = line + 7;
      char *name = strchr(mac, ' ');
      if (name) *name++ = '\0'; else name = mac;
      int connected = con && strstr(con, mac) != NULL;
      gtk_list_box_insert(GTK_LIST_BOX(listbox),
        make_row(name[0] ? name : mac, "device", mac, connected), -1);
      rows++;
    }
    gtk_list_box_insert(GTK_LIST_BOX(listbox), make_row("Scan for devices", "scan", NULL, 0), -1);
    gtk_list_box_insert(GTK_LIST_BOX(listbox), make_row("Power Off", "power-off", NULL, 0), -1);
    rows += 2;
  }

  free(dev);
  free(con);
  gtk_widget_show_all(listbox);
  { int vis = rows > 8 ? 8 : rows; if (vis < 1) vis = 1;
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scrolled), vis * 22);
    gtk_window_resize(GTK_WINDOW(win), 1, 1); }
  return G_SOURCE_CONTINUE;
}

static gboolean on_key(GtkWidget *w, GdkEventKey *e, gpointer d) {
  (void)w; (void)d;
  if (e->keyval == GDK_KEY_Escape) { gtk_main_quit(); return TRUE; }
  return FALSE;
}

static gboolean on_backdrop_click(GtkWidget *w, GdkEventButton *e, gpointer d) {
  (void)w; (void)e; (void)d;
  gtk_main_quit();
  return TRUE;
}

/* ---------- main ---------- */

int main(int argc, char **argv) {
  char dir[512];
  snprintf(dir, sizeof dir, "%s/.cache/supra-bluetooth", getenv("HOME"));
  g_mkdir_with_parents(dir, 0700);
  char pidpath[600];
  snprintf(pidpath, sizeof pidpath, "%s/app.pid", dir);
  FILE *pf = fopen(pidpath, "w");
  if (pf) { fprintf(pf, "%d\n", (int)getpid()); fclose(pf); }

  gtk_init(&argc, &argv);

  win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_layer_init_for_window(GTK_WINDOW(win));
  gtk_layer_set_layer(GTK_WINDOW(win), GTK_LAYER_SHELL_LAYER_OVERLAY);
  gtk_layer_set_keyboard_mode(GTK_WINDOW(win), GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);
  gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_TOP, TRUE);
  gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
  gtk_layer_set_margin(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_TOP, 4);
  gtk_layer_set_margin(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_RIGHT, 0);

  g_signal_connect(win, "key-press-event", G_CALLBACK(on_key), NULL);
  g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

  /* transparent fullscreen catcher under the popup: any click outside closes */
  backdrop = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_layer_init_for_window(GTK_WINDOW(backdrop));
  gtk_layer_set_layer(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_LAYER_TOP);
  gtk_layer_set_keyboard_mode(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
  gtk_layer_set_anchor(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_EDGE_TOP, TRUE);
  gtk_layer_set_anchor(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
  gtk_layer_set_anchor(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
  gtk_layer_set_anchor(GTK_WINDOW(backdrop), GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
  gtk_widget_set_name(backdrop, "backdrop");
  gtk_widget_set_app_paintable(backdrop, TRUE);
  GdkVisual *vis = gdk_screen_get_rgba_visual(gdk_screen_get_default());
  if (vis) gtk_widget_set_visual(backdrop, vis);
  g_signal_connect(backdrop, "button-press-event", G_CALLBACK(on_backdrop_click), NULL);
  g_signal_connect(backdrop, "destroy", G_CALLBACK(gtk_main_quit), NULL);

  GtkWidget *frame = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_name(frame, "frame");
  gtk_widget_set_size_request(frame, 240, -1);
  gtk_container_add(GTK_CONTAINER(win), frame);

  listbox = gtk_list_box_new();
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(listbox), GTK_SELECTION_BROWSE);
  g_signal_connect(listbox, "row-activated", G_CALLBACK(on_row_activated), NULL);
  scrolled = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_size_request(scrolled, 260, -1);
  gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(scrolled), 176);
  gtk_container_add(GTK_CONTAINER(scrolled), listbox);
  gtk_box_pack_start(GTK_BOX(frame), scrolled, TRUE, TRUE, 0);

  /* same look as the wifi popup / waybar tooltips */
  const char *css =
    "#frame { background-color: #000000; border: 2px solid #e8e6df; }\n"
    "#backdrop { background-color: rgba(0,0,0,0); }\n"
    "window { background-color: #000000; }\n"
    "scrolledwindow { background-color: #000000; }\n"
    "viewport { background-color: #000000; }\n"
    "label { color: #e8e6df; font-family: 'DejaVu Sans Mono', monospace; font-size: 12px; }\n"
    "list { background-color: #000000; }\n"
    "list row { background-color: #000000; color: #e8e6df; padding: 2px 8px; }\n"
    "list row:hover { background-color: #e8e6df; }\n"
    "list row:hover label { color: #000000; }\n"
    "list row:selected { background-color: #e8e6df; }\n"
    "list row:selected label { color: #000000; }\n";
  GtkCssProvider *prov = gtk_css_provider_new();
  gtk_css_provider_load_from_data(prov, css, -1, NULL);
  gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
    GTK_STYLE_PROVIDER(prov), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  refresh(NULL);
  g_timeout_add(2000, refresh, NULL);
  gtk_widget_show_all(win);
  gtk_widget_show(backdrop);
  gtk_widget_grab_focus(listbox);
  gtk_main();
  return 0;
}
