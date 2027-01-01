#include <gtk/gtk.h>
#include <string.h>

#define APP_NAME "Beryl Player Skin Creator"
#define APP_VERSION "1.0.0"
#define APP_ID "beryl-skin-creator"
#define N 38

/* Claves del formato .sck, etiquetas y valores iniciales (Adwaita) */
static const struct { const char *key, *label, *def; } F[N] = {
 {"window_bg","Fondo de ventana","#F6F5F4"}, {"window_border","Borde de ventana","#CDC7C2"},
 {"title_top","Barra de título (arriba)","#FAFAFA"}, {"title_bot","Barra de título (abajo)","#EBEBEB"},
 {"title_text","Texto de la barra","#2E3436"}, {"lcd_bg","Fondo LCD","#1E1E1E"},
 {"lcd_fg","Texto LCD","#3584E4"}, {"title_fg","Título de la canción","#2E3436"},
 {"time_meta_fg","Tiempo y metadatos","#5E5C64"}, {"spec_bg","Fondo del espectro","#1E1E1E"},
 {"spec_low","Espectro bajo","#1C71D8"}, {"spec_mid","Espectro medio","#3584E4"},
 {"spec_high","Espectro alto","#62A0EA"}, {"btn_top","Botón (arriba)","#FFFFFF"},
 {"btn_bot","Botón (abajo)","#EAE8E6"}, {"btn_fg","Texto del botón","#2E3436"},
 {"btn_border","Borde del botón","#C0BFBC"}, {"btn_active_bg","Botón activo","#3584E4"},
 {"btn_active_fg","Texto botón activo","#FFFFFF"}, {"led_on","LED encendido","#33D17A"},
 {"slider_trough","Riel del deslizador","#E1DFDC"}, {"slider_fill","Relleno del deslizador","#3584E4"},
 {"slider_knob","Perilla del deslizador","#FFFFFF"}, {"pl_bg","Fondo de la lista","#FFFFFF"},
 {"pl_fg","Texto de la lista","#2E3436"}, {"pl_sel_bg","Selección en la lista","#3584E4"},
 {"pl_sel_fg","Texto seleccionado","#FFFFFF"}, {"label_fg","Etiquetas","#3D3846"},
 {"grip_color","Agarre de tamaño","#9A9996"}, {"combo_bg","Fondo del combo","#FFFFFF"},
 {"combo_fg","Texto del combo","#2E3436"}, {"bar_trough","Riel de barra","#E1DFDC"},
 {"bar_fill","Relleno de barra","#3584E4"}, {"bar_knob","Perilla de barra","#FFFFFF"},
 {"eq_bar_fill","Barras del ecualizador","#3584E4"}, {"spec_bar_low","Barra de espectro baja","#1C71D8"},
 {"spec_bar_mid","Barra de espectro media","#3584E4"}, {"spec_bar_high","Barra de espectro alta","#62A0EA"}
};

static GtkWidget *win, *entry, *preview, *btn[N];
static GdkRGBA col[N];
static GdkPixbuf *icon;
static char *path;               /* archivo actual */
static GString *extra;           /* líneas desconocidas: se conservan */
static gboolean dirty;

static int idx(const char *k) {
    for (int i = 0; i < N; i++) if (!strcmp(F[i].key, k)) return i;
    return -1;
}

static void update_title(void) {
    char *base = path ? g_path_get_basename(path) : g_strdup("Sin título");
    char *t = g_strdup_printf("%s%s - %s", dirty ? "*" : "", base, APP_NAME);
    gtk_window_set_title(GTK_WINDOW(win), t);
    g_free(t); g_free(base);
}

static void changed(void) { dirty = TRUE; update_title(); gtk_widget_queue_draw(preview); }

static void on_color(GtkColorButton *b, gpointer i) {
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(b), &col[GPOINTER_TO_INT(i)]);
    changed();
}

static void refresh(const char *name) {
    for (int i = 0; i < N; i++) gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(btn[i]), &col[i]);
    gtk_entry_set_text(GTK_ENTRY(entry), name);
    dirty = FALSE; update_title(); gtk_widget_queue_draw(preview);
}

static void error_box(const char *msg) {
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL,
        GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", msg);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static char *choose(gboolean save) {
    GtkWidget *d = gtk_file_chooser_dialog_new(save ? "Guardar skin" : "Abrir skin",
        GTK_WINDOW(win), save ? GTK_FILE_CHOOSER_ACTION_SAVE : GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancelar", GTK_RESPONSE_CANCEL, save ? "_Guardar" : "_Abrir", GTK_RESPONSE_ACCEPT, NULL);
    GtkFileChooser *c = GTK_FILE_CHOOSER(d);
    GtkFileFilter *f = gtk_file_filter_new();
    gtk_file_filter_set_name(f, "Skins de Beryl (*.sck)");
    gtk_file_filter_add_pattern(f, "*.sck");
    gtk_file_chooser_add_filter(c, f);
    if (save) {
        char *n = g_strdup_printf("%s.sck", gtk_entry_get_text(GTK_ENTRY(entry)));
        g_strdelimit(n, "/", '_');
        gtk_file_chooser_set_current_name(c, n);
        g_free(n);
    }
    char *result = NULL;
    while (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        result = gtk_file_chooser_get_filename(c);
        if (!save) break;
        if (!g_str_has_suffix(result, ".sck")) {
            char *t = g_strconcat(result, ".sck", NULL);
            g_free(result); result = t;
        }
        if (!g_file_test(result, G_FILE_TEST_EXISTS)) break;
        GtkWidget *q = gtk_message_dialog_new(GTK_WINDOW(d), GTK_DIALOG_MODAL,
            GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "El archivo ya existe. ¿Reemplazarlo?");
        int r = gtk_dialog_run(GTK_DIALOG(q));
        gtk_widget_destroy(q);
        if (r == GTK_RESPONSE_YES) break;
        g_clear_pointer(&result, g_free);
    }
    gtk_widget_destroy(d);
    return result;
}

static gboolean save(gboolean as) {
    char *target = (!as && path) ? g_strdup(path) : choose(TRUE);
    if (!target) return FALSE;
    const char *name = gtk_entry_get_text(GTK_ENTRY(entry));
    GString *s = g_string_new(NULL);
    g_string_printf(s, "# Beryl Player Skin - %s\nname=%s\n", name, name);
    for (int i = 0; i < N; i++)
        g_string_append_printf(s, "%s=#%02X%02X%02X\n", F[i].key,
            (int)(col[i].red * 255 + .5), (int)(col[i].green * 255 + .5), (int)(col[i].blue * 255 + .5));
    g_string_append(s, extra->str);
    GError *e = NULL;
    gboolean ok = g_file_set_contents(target, s->str, s->len, &e);
    g_string_free(s, TRUE);
    if (ok) { g_free(path); path = target; dirty = FALSE; update_title(); }
    else { error_box(e->message); g_error_free(e); g_free(target); }
    return ok;
}

/* TRUE si se puede descartar el skin actual */
static gboolean confirm_discard(void) {
    if (!dirty) return TRUE;
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL,
        GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE, "Hay cambios sin guardar.");
    gtk_dialog_add_buttons(GTK_DIALOG(d), "Descartar", GTK_RESPONSE_REJECT,
        "Cancelar", GTK_RESPONSE_CANCEL, "Guardar", GTK_RESPONSE_ACCEPT, NULL);
    int r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
    if (r == GTK_RESPONSE_ACCEPT) return save(FALSE);
    return r == GTK_RESPONSE_REJECT;
}

static void new_skin(void) {
    for (int i = 0; i < N; i++) gdk_rgba_parse(&col[i], F[i].def);
    g_clear_pointer(&path, g_free);
    g_string_truncate(extra, 0);
    refresh("Nuevo skin");
}

static void load(const char *file) {
    char *data; GError *e = NULL;
    if (!g_file_get_contents(file, &data, NULL, &e)) { error_box(e->message); g_error_free(e); return; }
    if (!g_utf8_validate(data, -1, NULL)) { error_box("El archivo no es texto válido."); g_free(data); return; }
    GdkRGBA tmp[N];
    for (int i = 0; i < N; i++) gdk_rgba_parse(&tmp[i], F[i].def);
    GString *rest = g_string_new(NULL);
    char *name = NULL, **lines = g_strsplit(data, "\n", -1);
    int found = 0;
    for (int l = 0; lines[l]; l++) {
        char *line = g_strstrip(lines[l]);
        if (!*line || g_str_has_prefix(line, "# Beryl Player Skin")) continue;
        char *eq = *line == '#' ? NULL : strchr(line, '=');
        if (eq) {
            *eq = 0;
            char *k = g_strstrip(line), *v = g_strstrip(eq + 1);
            int i = idx(k);
            if (!strcmp(k, "name")) { g_free(name); name = g_strdup(v); continue; }
            if (i >= 0 && gdk_rgba_parse(&tmp[i], v)) { found++; continue; }
            g_string_append_printf(rest, "%s=%s\n", k, v);
        } else g_string_append_printf(rest, "%s\n", line);
    }
    if (found) {
        memcpy(col, tmp, sizeof col);
        g_string_assign(extra, rest->str);
        g_free(path); path = g_strdup(file);
        if (!name) {
            name = g_path_get_basename(file);
            if (g_str_has_suffix(name, ".sck")) name[strlen(name) - 4] = 0;
        }
        refresh(name);
    } else error_box("No es un skin .sck válido.");
    g_free(name); g_strfreev(lines); g_string_free(rest, TRUE); g_free(data);
}

static void on_new(void) { if (confirm_discard()) new_skin(); }
static void on_open(void) {
    if (!confirm_discard()) return;
    char *f = choose(FALSE);
    if (f) { load(f); g_free(f); }
}
static void on_save(void) { save(FALSE); }
static void on_save_as(void) { save(TRUE); }
static gboolean on_delete(void) { return !confirm_discard(); }

static GtkWidget *icon_image(int size) {
    if (!icon) return gtk_image_new_from_icon_name("image-missing", GTK_ICON_SIZE_DIALOG);
    int w = gdk_pixbuf_get_width(icon) * size / gdk_pixbuf_get_height(icon);
    GdkPixbuf *p = gdk_pixbuf_scale_simple(icon, w, size, GDK_INTERP_BILINEAR);
    GtkWidget *img = gtk_image_new_from_pixbuf(p);
    g_object_unref(p);
    return img;
}

static GtkWidget *label(const char *markup) {
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_label_set_justify(GTK_LABEL(l), GTK_JUSTIFY_CENTER);
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 46);
    return l;
}

static void on_close_about(GtkWidget *d) {
    gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_CLOSE);
}

static void on_about(void) {
    GtkWidget *d = gtk_dialog_new();
    gtk_window_set_title(GTK_WINDOW(d), "About");
    gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(win));
    gtk_window_set_modal(GTK_WINDOW(d), TRUE);
    gtk_window_set_resizable(GTK_WINDOW(d), FALSE);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(d));
    gtk_container_set_border_width(GTK_CONTAINER(box), 18);
    gtk_box_set_spacing(GTK_BOX(box), 10);
    gtk_container_add(GTK_CONTAINER(box), icon_image(128));
    gtk_container_add(GTK_CONTAINER(box), label("<span size='x-large' weight='bold'>" APP_NAME "</span>"));
    gtk_container_add(GTK_CONTAINER(box), label("Versión " APP_VERSION));
    gtk_container_add(GTK_CONTAINER(box),
        label("Crea, abre, edita y guarda skins .sck para Beryl Player con vista previa en vivo."));
    GtkWidget *cred = label("Creado por Alan Rodriguez &lt;taketoalan@gmail.com&gt;\n"
        "Asistido por @Gemini AI @ Open Code Big Pickle @ Claude Sonnet 5.6");
    gtk_container_add(GTK_CONTAINER(box), cred);
    /* Fila de botones: Créditos a la izquierda, Cerrar a la derecha */
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    GtkWidget *b_cred = gtk_button_new_with_label("Créditos");
    GtkWidget *b_close = gtk_button_new_with_label("Cerrar");
    gtk_box_pack_start(GTK_BOX(row), b_cred, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(row), b_close, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(box), row, FALSE, FALSE, 0);
    g_signal_connect_swapped(b_cred, "clicked", G_CALLBACK(gtk_widget_show), cred);
    g_signal_connect_swapped(b_close, "clicked", G_CALLBACK(on_close_about), d);
    gtk_widget_show_all(d);
    gtk_widget_hide(cred);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static void rect(cairo_t *c, const char *k, double x, double y, double w, double h) {
    gdk_cairo_set_source_rgba(c, &col[idx(k)]);
    cairo_rectangle(c, x, y, w, h);
    cairo_fill(c);
}

static void text(cairo_t *c, const char *k, double x, double y, const char *s) {
    gdk_cairo_set_source_rgba(c, &col[idx(k)]);
    cairo_move_to(c, x, y);
    cairo_show_text(c, s);
}

static void gradient(cairo_t *c, const char *a, const char *b, double x, double y, double w, double h) {
    cairo_pattern_t *p = cairo_pattern_create_linear(0, y, 0, y + h);
    GdkRGBA *u = &col[idx(a)], *v = &col[idx(b)];
    cairo_pattern_add_color_stop_rgb(p, 0, u->red, u->green, u->blue);
    cairo_pattern_add_color_stop_rgb(p, 1, v->red, v->green, v->blue);
    cairo_set_source(c, p);
    cairo_rectangle(c, x, y, w, h);
    cairo_fill(c);
    cairo_pattern_destroy(p);
}

static gboolean on_draw(GtkWidget *wg, cairo_t *c) {
    (void)wg;
    cairo_set_font_size(c, 12);
    rect(c, "window_border", 0, 0, 340, 404);
    rect(c, "window_bg", 2, 2, 336, 400);
    gradient(c, "title_top", "title_bot", 2, 2, 336, 28);
    text(c, "title_text", 12, 21, "Beryl Player");
    rect(c, "lcd_bg", 12, 40, 316, 56);
    text(c, "lcd_fg", 22, 62, "01:23");
    text(c, "lcd_fg", 22, 84, "320 kbps  44 kHz");
    rect(c, "led_on", 308, 50, 9, 9);
    text(c, "title_fg", 12, 114, "Artista - Canción de ejemplo");
    text(c, "time_meta_fg", 12, 130, "Álbum · 2027");
    rect(c, "spec_bg", 12, 138, 316, 56);
    const char *s[] = {"spec_low", "spec_mid", "spec_high"};
    const char *sb[] = {"spec_bar_low", "spec_bar_mid", "spec_bar_high"};
    for (int i = 0; i < 24; i++) {
        int h = 12 + (i * 17) % 38;
        rect(c, s[i / 8], 18 + i * 9, 190 - h, 7, h);
        if (i < 9) rect(c, sb[i / 3], 244 + i * 9, 190 - h, 7, h);
    }
    rect(c, "slider_trough", 12, 204, 316, 6);
    rect(c, "slider_fill", 12, 204, 130, 6);
    rect(c, "slider_knob", 138, 200, 10, 14);
    rect(c, "bar_trough", 12, 222, 200, 6);
    rect(c, "bar_fill", 12, 222, 120, 6);
    rect(c, "bar_knob", 128, 218, 10, 14);
    for (int i = 0; i < 8; i++) rect(c, "eq_bar_fill", 230 + i * 12, 236 - (6 + i * 5 % 17), 8, 6 + i * 5 % 17);
    const char *b[] = {"⏮", "▶", "⏸", "⏭"};
    for (int i = 0; i < 4; i++) {
        double x = 12 + i * 50;
        rect(c, "btn_border", x, 244, 44, 28);
        if (i == 1) rect(c, "btn_active_bg", x + 1, 245, 42, 26);
        else gradient(c, "btn_top", "btn_bot", x + 1, 245, 42, 26);
        text(c, i == 1 ? "btn_active_fg" : "btn_fg", x + 17, 263, b[i]);
    }
    rect(c, "combo_bg", 220, 244, 108, 28);
    text(c, "combo_fg", 228, 263, "Rock      ▾");
    text(c, "label_fg", 12, 292, "Lista de reproducción");
    rect(c, "pl_bg", 12, 300, 316, 86);
    rect(c, "pl_sel_bg", 12, 322, 316, 20);
    text(c, "pl_fg", 20, 316, "1. Primera pista");
    text(c, "pl_sel_fg", 20, 336, "2. Pista seleccionada");
    text(c, "pl_fg", 20, 358, "3. Tercera pista");
    for (int i = 0; i < 3; i++) rect(c, "grip_color", 332 - i * 5, 394, 3, 3);
    return FALSE;
}

static GdkPixbuf *load_icon(void) {
    char *exe = g_file_read_link("/proc/self/exe", NULL);
    char *dir = exe ? g_path_get_dirname(exe) : g_strdup(".");
    char *p = g_build_filename(dir, "beryl_icon.png", NULL);
    GdkPixbuf *pix = gdk_pixbuf_new_from_file(p, NULL);
    g_free(p);
    if (!pix) {
        p = g_build_filename(dir, "..", "share", APP_ID, "beryl_icon.png", NULL);
        pix = gdk_pixbuf_new_from_file(p, NULL);
        g_free(p);
    }
    g_free(dir); g_free(exe);
    return pix;
}

static void button(GtkWidget *box, const char *text, GCallback cb, const char *accel_key,
                   GtkAccelGroup *ag) {
    GtkWidget *b = gtk_button_new_with_label(text);
    g_signal_connect(b, "clicked", cb, NULL);
    if (accel_key) {
        guint k; GdkModifierType m;
        gtk_accelerator_parse(accel_key, &k, &m);
        gtk_widget_add_accelerator(b, "clicked", ag, k, m, 0);
    }
    gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
}

int main(int argc, char **argv) {
    g_set_prgname(APP_ID);
    gtk_init(&argc, &argv);
    gdk_set_program_class(APP_ID);
    icon = load_icon();
    if (icon) gtk_window_set_default_icon(icon);   /* ventana y barra de tareas */
    extra = g_string_new(NULL);

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(win), 760, 580);
    g_signal_connect(win, "delete-event", G_CALLBACK(on_delete), NULL);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    GtkAccelGroup *ag = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(win), ag);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(root), 12);
    gtk_container_add(GTK_CONTAINER(win), root);

    GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(head), icon_image(48), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(head), label("<span size='x-large' weight='bold'>Cambie los valores para crear su skin</span>"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), head, FALSE, FALSE, 0);

    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    button(bar, "Nuevo", G_CALLBACK(on_new), "<Control>n", ag);
    button(bar, "Abrir", G_CALLBACK(on_open), "<Control>o", ag);
    button(bar, "Guardar", G_CALLBACK(on_save), "<Control>s", ag);
    button(bar, "Guardar como", G_CALLBACK(on_save_as), "<Control><Shift>s", ag);
    button(bar, "About", G_CALLBACK(on_about), NULL, ag);
    gtk_box_pack_start(GTK_BOX(root), bar, FALSE, FALSE, 0);

    GtkWidget *nbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(nbox), gtk_label_new("Nombre del skin:"), FALSE, FALSE, 0);
    entry = gtk_entry_new();
    gtk_box_pack_start(GTK_BOX(nbox), entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), nbox, FALSE, FALSE, 0);

    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    for (int i = 0; i < N; i++) {
        GtkWidget *l = gtk_label_new(F[i].label);
        gtk_widget_set_halign(l, GTK_ALIGN_START);
        gtk_widget_set_hexpand(l, TRUE);
        gtk_widget_set_tooltip_text(l, F[i].key);
        btn[i] = gtk_color_button_new();
        g_signal_connect(btn[i], "color-set", G_CALLBACK(on_color), GINT_TO_POINTER(i));
        gtk_grid_attach(GTK_GRID(grid), l, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), btn[i], 1, i, 1, 1);
    }
    gtk_container_add(GTK_CONTAINER(scroll), grid);
    gtk_box_pack_start(GTK_BOX(main_box), scroll, TRUE, TRUE, 0);
    preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(preview, 340, 404);
    gtk_widget_set_valign(preview, GTK_ALIGN_START);
    g_signal_connect(preview, "draw", G_CALLBACK(on_draw), NULL);
    gtk_box_pack_start(GTK_BOX(main_box), preview, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), main_box, TRUE, TRUE, 0);

    g_signal_connect(entry, "changed", G_CALLBACK(changed), NULL);
    new_skin();
    if (argc > 1) load(argv[1]);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
