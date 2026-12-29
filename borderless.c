// Preload shim: strip X11 server-side decorations and shape the minimized notch so its
// rounded left edge is a real cutout rather than opaque corner pixels.
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <xcb/shape.h>
#include <xcb/xcb.h>

typedef xcb_void_cookie_t (*xcb_map_window_fn)(xcb_connection_t *, xcb_window_t);
typedef xcb_void_cookie_t (*xcb_configure_window_fn)(xcb_connection_t *, xcb_window_t, uint16_t, const void *);
typedef xcb_void_cookie_t (*xcb_configure_window_checked_fn)(xcb_connection_t *, xcb_window_t, uint16_t, const void *);
typedef xcb_void_cookie_t (*xcb_change_property_fn)(xcb_connection_t *, uint8_t, xcb_window_t, xcb_atom_t, xcb_atom_t, uint8_t, uint32_t, const void *);
typedef xcb_generic_event_t *(*xcb_poll_for_event_fn)(xcb_connection_t *);

static xcb_connection_t *g_conn = NULL;
static xcb_window_t g_win = 0;
static xcb_window_t g_root = 0;
static char g_last_shape_cmd[128] = {0};
static int g_geo_valid = 0;
static int g_geo_x = 0, g_geo_y = 0, g_geo_w = 0, g_geo_h = 0;
static int g_drag_frame = 0;
static int g_drag_origin_x = 0, g_drag_origin_y = 0;
static int g_drag_anchor_left = 0, g_drag_anchor_top = 0;
static int g_geo_hold = 0;
static int g_pending_wn = 0;
static uint32_t g_pending_w = 0, g_pending_h = 0;
static xcb_font_t g_cursor_font = 0;
static uint32_t g_cursor_ids[7] = {0};
static xcb_atom_t intern_atom(xcb_connection_t *c, const char *name);
static void apply_notch_shape(xcb_connection_t *c, xcb_window_t w, int width, int height);

static void apply_cursor_kind(xcb_connection_t *c, xcb_window_t w, int kind) {
    if (!c || !w || kind < 0 || kind > 6) return;
    static const uint16_t glyphs[7] = {0u, 108u, 116u, 134u, 136u, 12u, 14u};
    uint32_t cid = XCB_CURSOR_NONE;
    if (kind != 0) {
        if (!g_cursor_font) {
            g_cursor_font = xcb_generate_id(c);
            xcb_open_font(c, g_cursor_font, 6u, "cursor");
        }
        if (!g_cursor_ids[kind]) {
            uint16_t g = glyphs[kind];
            xcb_cursor_t created = xcb_generate_id(c);
            xcb_create_glyph_cursor(c, created, g_cursor_font, g_cursor_font,
                                    g, (uint16_t)(g + 1u),
                                    0u, 0u, 0u, 0xFFFFu, 0xFFFFu, 0xFFFFu);
            g_cursor_ids[kind] = created;
        }
        cid = g_cursor_ids[kind];
    }
    xcb_change_window_attributes(c, w, XCB_CW_CURSOR, &cid);
    xcb_flush(c);
}

static void request_native_minimize(xcb_connection_t *c, xcb_window_t w) {
    if (!c || !w) return;
    xcb_atom_t change_state = intern_atom(c, "WM_CHANGE_STATE");
    if (change_state == XCB_ATOM_NONE) return;
    xcb_window_t root = g_root;
    if (!root) {
        const xcb_setup_t *setup = xcb_get_setup(c);
        if (setup) root = xcb_setup_roots_iterator(setup).data->root;
    }
    if (!root) return;
    xcb_client_message_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32u;
    ev.window = w;
    ev.type = change_state;
    ev.data.data32[0] = 3u; // IconicState
    uint32_t mask = XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY;
    xcb_send_event(c, 0, root, mask, (const char *)&ev);
    xcb_flush(c);
}

static int shaped_window_mode(void) {
    const char *v = getenv("ARDIA_COMPANION_SHAPED_WINDOW");
    return v != NULL && v[0] != '\0';
}

// Keep the window's right edge fixed while a width change arrives before the
// matching origin update. Sending X together with W/H avoids an intermediate
// configure frame that would visibly bounce the right-docked window.
static void prepare_configure(xcb_window_t w, uint16_t *mask, uint32_t out[4],
                              const void *value_list, int *xo, int *yo, int *wo, int *ho) {
    const uint32_t *in = (const uint32_t *)value_list;
    uint16_t m = *mask;
    int idx = 0;
    int x = g_geo_x, y = g_geo_y, width = g_geo_w, height = g_geo_h;
    if (m & XCB_CONFIG_WINDOW_X) x = (int)in[idx++];
    if (m & XCB_CONFIG_WINDOW_Y) y = (int)in[idx++];
    if (m & XCB_CONFIG_WINDOW_WIDTH) width = (int)in[idx++];
    if (m & XCB_CONFIG_WINDOW_HEIGHT) height = (int)in[idx++];
    if (w == g_win && g_geo_valid && shaped_window_mode() && g_drag_frame) {
        if ((m & XCB_CONFIG_WINDOW_WIDTH) && !(m & XCB_CONFIG_WINDOW_X) && g_drag_anchor_left) {
            int right = g_geo_x + g_geo_w;
            x = right - width;
            m |= XCB_CONFIG_WINDOW_X;
        }
        if ((m & XCB_CONFIG_WINDOW_HEIGHT) && !(m & XCB_CONFIG_WINDOW_Y) && g_drag_anchor_top) {
            int bottom = g_geo_y + g_geo_h;
            y = bottom - height;
            m |= XCB_CONFIG_WINDOW_Y;
        }
    }
    int oi = 0;
    if (m & XCB_CONFIG_WINDOW_X) out[oi++] = (uint32_t)(int32_t)x;
    if (m & XCB_CONFIG_WINDOW_Y) out[oi++] = (uint32_t)(int32_t)y;
    if (m & XCB_CONFIG_WINDOW_WIDTH) out[oi++] = (uint32_t)width;
    if (m & XCB_CONFIG_WINDOW_HEIGHT) out[oi++] = (uint32_t)height;
    *mask = m;
    if (xo) *xo = x;
    if (yo) *yo = y;
    if (wo) *wo = width;
    if (ho) *ho = height;
}

static void post_configure(xcb_connection_t *c, xcb_window_t w, uint16_t mask,
                           int x, int y, int width, int height) {
    if (w == g_win && g_geo_valid) {
        if (mask & XCB_CONFIG_WINDOW_X) g_geo_x = x;
        if (mask & XCB_CONFIG_WINDOW_Y) g_geo_y = y;
        if (mask & XCB_CONFIG_WINDOW_WIDTH) g_geo_w = width;
        if (mask & XCB_CONFIG_WINDOW_HEIGHT) g_geo_h = height;
    }
    if (c && (mask & (XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT))) {
        if (width > 0 && height > 0) apply_notch_shape(c, w, width, height);
    }
}

static void flush_pending_size(xcb_connection_t *c) {
    if (!g_pending_wn) return;
    xcb_window_t w = g_win;
    uint32_t pw = g_pending_w, ph = g_pending_h;
    g_pending_wn = 0;
    if (!c || !w) return;
    static xcb_configure_window_fn real_cfg = NULL;
    if (!real_cfg) real_cfg = (xcb_configure_window_fn)dlsym(RTLD_NEXT, "xcb_configure_window");
    if (!real_cfg) return;
    uint32_t vals[2] = { pw, ph };
    (void)real_cfg(c, w, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals);
    if (g_geo_valid) { g_geo_w = (int)pw; g_geo_h = (int)ph; }
    if (pw > 0 && ph > 0) apply_notch_shape(c, w, (int)pw, (int)ph);
    xcb_flush(c);
}

static int merge_pending_size(uint16_t *value_mask, const void **value_list, uint32_t merged[4]) {
    if (!g_pending_wn || !(*value_mask & (XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y))) return 0;
    const uint32_t *in = (const uint32_t *)(*value_list);
    uint16_t m = *value_mask;
    int idx = 0, oi = 0;
    if (m & XCB_CONFIG_WINDOW_X) merged[oi++] = in[idx++];
    if (m & XCB_CONFIG_WINDOW_Y) merged[oi++] = in[idx++];
    if (m & XCB_CONFIG_WINDOW_WIDTH) merged[oi++] = in[idx++];
    else if (g_pending_wn) { m |= XCB_CONFIG_WINDOW_WIDTH; merged[oi++] = g_pending_w; }
    if (m & XCB_CONFIG_WINDOW_HEIGHT) merged[oi++] = in[idx++];
    else if (g_pending_wn) { m |= XCB_CONFIG_WINDOW_HEIGHT; merged[oi++] = g_pending_h; }
    *value_mask = m;
    *value_list = merged;
    g_pending_wn = 0;
    return 1;
}
static int g_drop_counter = 0;
static uint8_t g_hotkey_code = 0;
static int g_hotkey_registered = 0;

static xcb_atom_t intern_atom(xcb_connection_t *c, const char *name) {
    if (!c || !name) return XCB_ATOM_NONE;
    xcb_intern_atom_cookie_t ck = xcb_intern_atom(c, 0, (uint16_t)strlen(name), name);
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(c, ck, NULL);
    xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
    free(r);
    return a;
}

static void mkdir_p(const char *path) {
    if (!path || !path[0]) return;
    char tmp[2048];
    size_t n = strlen(path);
    if (n >= sizeof(tmp)) return;
    memcpy(tmp, path, n + 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            mkdir(tmp, 0700);
            *p = '/';
        }
    }
    mkdir(tmp, 0700);
}

static void cache_root(char *out, size_t cap) {
    const char *xdg = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0]) snprintf(out, cap, "%s/ardia-companion", xdg);
    else snprintf(out, cap, "%s/.cache/ardia-companion", (home && home[0]) ? home : "/tmp");
}

static void write_summon_inbox(void) {
    char dir[2048];
    char path[2200];
    cache_root(dir, sizeof(dir));
    mkdir_p(dir);
    snprintf(path, sizeof(path), "%s/summon-inbox", dir);
    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd < 0) return;
    (void)!write(fd, "summon\n", 7);
    close(fd);
}

static uint8_t find_space_keycode(xcb_connection_t *c) {
    const xcb_setup_t *setup = xcb_get_setup(c);
    if (!setup) return 0;
    uint8_t count = (uint8_t)(setup->max_keycode - setup->min_keycode + 1u);
    xcb_get_keyboard_mapping_cookie_t ck = xcb_get_keyboard_mapping(c, setup->min_keycode, count);
    xcb_get_keyboard_mapping_reply_t *rep = xcb_get_keyboard_mapping_reply(c, ck, NULL);
    if (!rep) return 0;
    int per = rep->keysyms_per_keycode;
    int total = xcb_get_keyboard_mapping_keysyms_length(rep);
    const xcb_keysym_t *syms = xcb_get_keyboard_mapping_keysyms(rep);
    uint8_t code = 0;
    if (per > 0) {
        for (int i = 0; i < total; i++) {
            if (syms[i] == 0x20u) {
                code = (uint8_t)(setup->min_keycode + (i / per));
                break;
            }
        }
    }
    free(rep);
    return code;
}

#define MAX_INPUT_DEVICES 64

typedef struct {
    int fd;
    int lctrl;
    int rctrl;
    int lalt;
    int ralt;
} InputDevice;

static InputDevice g_devs[MAX_INPUT_DEVICES];
static int g_dev_count = 0;
static int g_evdev_started = 0;

static int bit_test(const uint8_t *bits, int code) {
    return (bits[code / 8] >> (code % 8)) & 1;
}

static int input_key_down(int fd, uint8_t *keys, size_t cap, int code) {
    if ((size_t)(code / 8) >= cap) return 0;
    return bit_test(keys, code);
}

// Wayland compositors do not forward global keys to XGrabKey, so read keyboard devices
// directly when the user has input permission. X11 grabs remain the fallback.
static void scan_input_devices(void) {
    DIR *dir = opendir("/dev/input");
    if (!dir) return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && g_dev_count < MAX_INPUT_DEVICES) {
        if (strncmp(ent->d_name, "event", 5) != 0) continue;
        char path[256];
        snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        uint8_t evbits[EV_MAX / 8 + 1];
        uint8_t keybits[KEY_MAX / 8 + 1];
        memset(evbits, 0, sizeof(evbits));
        memset(keybits, 0, sizeof(keybits));
        if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0
            || ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits) < 0
            || !bit_test(evbits, EV_KEY) || !bit_test(keybits, KEY_SPACE)) {
            close(fd);
            continue;
        }
        uint8_t held[KEY_MAX / 8 + 1];
        memset(held, 0, sizeof(held));
        (void)ioctl(fd, EVIOCGKEY(sizeof(held)), held);
        InputDevice *d = &g_devs[g_dev_count++];
        d->fd = fd;
        d->lctrl = input_key_down(fd, held, sizeof(held), KEY_LEFTCTRL);
        d->rctrl = input_key_down(fd, held, sizeof(held), KEY_RIGHTCTRL);
        d->lalt = input_key_down(fd, held, sizeof(held), KEY_LEFTALT);
        d->ralt = input_key_down(fd, held, sizeof(held), KEY_RIGHTALT);
    }
    closedir(dir);
}

static void *input_listener(void *arg) {
    (void)arg;
    for (;;) {
        if (g_dev_count <= 0) {
            scan_input_devices();
            if (g_dev_count <= 0) {
                sleep(3);
                continue;
            }
        }
        struct pollfd pfds[MAX_INPUT_DEVICES];
        for (int i = 0; i < g_dev_count; i++) {
            pfds[i].fd = g_devs[i].fd;
            pfds[i].events = POLLIN;
            pfds[i].revents = 0;
        }
        int ready = poll(pfds, (nfds_t)g_dev_count, 1000);
        if (ready <= 0) continue;
        for (int i = 0; i < g_dev_count; i++) {
            if (!(pfds[i].revents & POLLIN)) continue;
            InputDevice *d = &g_devs[i];
            struct input_event evs[64];
            for (;;) {
                ssize_t n = read(d->fd, evs, sizeof(evs));
                if (n <= 0) break;
                size_t count = (size_t)n / sizeof(struct input_event);
                for (size_t k = 0; k < count; k++) {
                    struct input_event *ev = &evs[k];
                    if (ev->type != EV_KEY) continue;
                    int down = ev->value != 0;
                    if (ev->code == KEY_LEFTCTRL) d->lctrl = down;
                    else if (ev->code == KEY_RIGHTCTRL) d->rctrl = down;
                    else if (ev->code == KEY_LEFTALT) d->lalt = down;
                    else if (ev->code == KEY_RIGHTALT) d->ralt = down;
                    else if (ev->code == KEY_SPACE && ev->value == 1 && (d->lctrl || d->rctrl) && (d->lalt || d->ralt)) {
                        write_summon_inbox();
                    }
                }
            }
        }
    }
    return NULL;
}

static void start_input_listener(void) {
    if (g_evdev_started) return;
    g_evdev_started = 1;
    pthread_t th;
    if (pthread_create(&th, NULL, input_listener, NULL) == 0) {
        pthread_detach(th);
    }
}

static void register_summon_hotkey(xcb_connection_t *c) {
    if (g_hotkey_registered) return;
    g_hotkey_registered = 1;
    start_input_listener();
    if (!c) return;
    xcb_screen_iterator_t it = xcb_setup_roots_iterator(xcb_get_setup(c));
    if (!it.data) return;
    g_root = it.data->root;
    g_hotkey_code = find_space_keycode(c);
    if (!g_hotkey_code || !g_root) return;
    const uint16_t base = XCB_MOD_MASK_CONTROL | XCB_MOD_MASK_1;
    const uint16_t extra[4] = { 0u, XCB_MOD_MASK_LOCK, XCB_MOD_MASK_2, XCB_MOD_MASK_LOCK | XCB_MOD_MASK_2 };
    for (int i = 0; i < 4; i++) {
        xcb_grab_key(c, 1u, g_root, (uint16_t)(base | extra[i]), g_hotkey_code,
                     XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC);
    }
    xcb_flush(c);
}

static void activate_summon_window(xcb_connection_t *c) {
    if (!c || !g_win) return;
    write_summon_inbox();
    xcb_atom_t active = intern_atom(c, "_NET_ACTIVE_WINDOW");
    if (active != XCB_ATOM_NONE && g_root != 0) {
        xcb_client_message_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.response_type = XCB_CLIENT_MESSAGE;
        ev.format = 32;
        ev.window = g_win;
        ev.type = active;
        ev.data.data32[0] = 1u;
        ev.data.data32[1] = XCB_CURRENT_TIME;
        ev.data.data32[2] = g_win;
        ev.data.data32[3] = 0u;
        ev.data.data32[4] = 0u;
        uint32_t mask = XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY;
        xcb_send_event(c, 0, g_root, mask, (const char *)&ev);
    }
    xcb_set_input_focus(c, XCB_INPUT_FOCUS_POINTER_ROOT, g_win, XCB_CURRENT_TIME);
    xcb_flush(c);
}

static void write_inbox_path(const char *path) {
    char dir[2048];
    char inbox[2200];
    cache_root(dir, sizeof(dir));
    mkdir_p(dir);
    snprintf(inbox, sizeof(inbox), "%s/drop-inbox", dir);
    int fd = open(inbox, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd < 0) return;
    size_t n = strlen(path);
    (void)!write(fd, path, n);
    (void)!write(fd, "\n", 1);
    close(fd);
}

static void uri_to_path(const char *uri, char *out, size_t cap) {
    if (!uri || !out || cap == 0) return;
    out[0] = 0;
    const char *p = uri;
    if (strncmp(p, "file://", 7) == 0) {
        p += 7;
        if (strncmp(p, "localhost/", 10) == 0) p += 9;
    }
    size_t j = 0;
    for (; *p && j + 1 < cap; p++) {
        if (*p == '\r' || *p == '\n' || *p == '\0') break;
        if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char hex[3] = { p[1], p[2], 0 };
            out[j++] = (char)strtol(hex, NULL, 16);
            p += 2;
        } else {
            out[j++] = *p;
        }
    }
    out[j] = 0;
}

static int first_uri_path(const uint8_t *buf, uint32_t len, char *out, size_t cap) {
    if (!buf || !out || cap == 0) return 0;
    out[0] = 0;
    uint32_t start = 0;
    for (uint32_t i = 0; i <= len; i++) {
        if (i == len || buf[i] == '\n' || buf[i] == '\r') {
            uint32_t n = i - start;
            if (n > 0 && buf[start] != '#' && n < 2048) {
                char line[2048];
                memcpy(line, buf + start, n);
                line[n] = 0;
                if (strncmp(line, "file://", 7) == 0) {
                    uri_to_path(line, out, cap);
                    return out[0] != 0;
                }
            }
            start = i + 1;
        }
    }
    return 0;
}

static uint8_t *fetch_selection(xcb_connection_t *dc, xcb_window_t dw,
                                xcb_atom_t selection, xcb_atom_t target,
                                xcb_atom_t prop, uint32_t when,
                                uint32_t *out_len) {
    *out_len = 0;
    xcb_convert_selection(dc, dw, selection, target, prop, when);
    xcb_flush(dc);
    int fd = xcb_get_file_descriptor(dc);
    for (int iter = 0; iter < 120; iter++) {
        xcb_generic_event_t *ev;
        while ((ev = xcb_poll_for_event(dc)) != NULL) {
            uint8_t type = ev->response_type & ~0x80u;
            if (type == XCB_SELECTION_NOTIFY) {
                xcb_selection_notify_event_t *sn = (xcb_selection_notify_event_t *)ev;
                if (sn->property != XCB_ATOM_NONE) {
                    xcb_get_property_cookie_t ck = xcb_get_property(
                        dc, 0, dw, prop, XCB_GET_PROPERTY_TYPE_ANY, 0, 4u * 1024u * 1024u);
                    xcb_get_property_reply_t *rep = xcb_get_property_reply(dc, ck, NULL);
                    if (rep) {
                        uint32_t n = (uint32_t)xcb_get_property_value_length(rep);
                        if (n > 0) {
                            uint8_t *buf = malloc(n);
                            if (buf) {
                                memcpy(buf, xcb_get_property_value(rep), n);
                                *out_len = n;
                            }
                            free(rep);
                            free(ev);
                            return buf;
                        }
                        free(rep);
                    }
                }
                free(ev);
                return NULL;
            }
            free(ev);
        }
        struct pollfd pfd;
        memset(&pfd, 0, sizeof(pfd));
        pfd.fd = fd;
        pfd.events = POLLIN;
        (void)poll(&pfd, 1, 10);
    }
    return NULL;
}

static void send_xdnd_status(xcb_connection_t *c, xcb_window_t win, xcb_window_t src,
                             xcb_atom_t msg_type, xcb_atom_t action, int accept) {
    xcb_client_message_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32;
    ev.window = src;
    ev.type = msg_type;
    ev.data.data32[0] = win;
    ev.data.data32[1] = accept ? 1u : 0u;
    ev.data.data32[2] = 0;
    ev.data.data32[3] = 0;
    ev.data.data32[4] = accept ? action : 0;
    xcb_send_event(c, 0, src, XCB_EVENT_MASK_NO_EVENT, (const char *)&ev);
    xcb_flush(c);
}

static void send_xdnd_finished(xcb_connection_t *c, xcb_window_t win, xcb_window_t src,
                               xcb_atom_t msg_type, xcb_atom_t action, int accept) {
    xcb_client_message_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32;
    ev.window = src;
    ev.type = msg_type;
    ev.data.data32[0] = win;
    ev.data.data32[1] = accept ? 1u : 0u;
    ev.data.data32[2] = accept ? action : 0;
    ev.data.data32[3] = 0;
    ev.data.data32[4] = 0;
    xcb_send_event(c, 0, src, XCB_EVENT_MASK_NO_EVENT, (const char *)&ev);
    xcb_flush(c);
}

static int handle_xdnd(xcb_connection_t *c, xcb_client_message_event_t *cm) {
    static xcb_atom_t a_enter = 0, a_pos = 0, a_status = 0, a_drop = 0;
    static xcb_atom_t a_finished = 0, a_leave = 0, a_copy = 0, a_selection = 0;
    static xcb_atom_t a_uri = 0, a_png = 0, a_prop = 0;
    if (!a_enter) {
        a_enter = intern_atom(c, "XdndEnter");
        a_pos = intern_atom(c, "XdndPosition");
        a_status = intern_atom(c, "XdndStatus");
        a_drop = intern_atom(c, "XdndDrop");
        a_finished = intern_atom(c, "XdndFinished");
        a_leave = intern_atom(c, "XdndLeave");
        a_copy = intern_atom(c, "XdndActionCopy");
        a_selection = intern_atom(c, "XdndSelection");
        a_uri = intern_atom(c, "text/uri-list");
        a_png = intern_atom(c, "image/png");
        a_prop = intern_atom(c, "ARDIACOMP_DROP");
    }
    if (cm->type == a_enter) return 1;
    if (cm->type == a_leave) return 1;
    if (cm->type == a_pos) {
        send_xdnd_status(c, g_win, cm->data.data32[0], a_status, a_copy, 1);
        return 1;
    }
    if (cm->type == a_drop) {
        xcb_window_t src = cm->data.data32[0];
        uint32_t when = cm->data.data32[2];
        int accepted = 0;
        xcb_connection_t *dc = xcb_connect(NULL, NULL);
        if (dc && !xcb_connection_has_error(dc)) {
            xcb_screen_iterator_t it = xcb_setup_roots_iterator(xcb_get_setup(dc));
            xcb_screen_t *screen = it.data;
            if (screen) {
                xcb_window_t dw = xcb_generate_id(dc);
                uint32_t vals[1] = { 0 };
                xcb_create_window(dc, XCB_COPY_FROM_PARENT, dw, screen->root, 0, 0, 1, 1, 0,
                                  XCB_WINDOW_CLASS_INPUT_ONLY, XCB_COPY_FROM_PARENT, 0, vals);
                xcb_flush(dc);
                uint32_t len = 0;
                uint8_t *data = fetch_selection(dc, dw, a_selection, a_uri, a_prop, when, &len);
                char path[2048];
                path[0] = 0;
                if (data && len > 0) {
                    (void)first_uri_path(data, len, path, sizeof(path));
                    free(data);
                }
                if (path[0]) {
                    write_inbox_path(path);
                    accepted = 1;
                } else {
                    data = fetch_selection(dc, dw, a_selection, a_png, a_prop, when, &len);
                    if (data && len > 0) {
                        char dir[2048], outpath[2200];
                        cache_root(dir, sizeof(dir));
                        snprintf(outpath, sizeof(outpath), "%s/drop-%ld-%d.png", dir, (long)getpid(), ++g_drop_counter);
                        int fd = open(outpath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
                        if (fd >= 0) {
                            size_t off = 0;
                            while (off < len) {
                                ssize_t w = write(fd, data + off, len - off);
                                if (w <= 0) break;
                                off += (size_t)w;
                            }
                            close(fd);
                            if (off == len) {
                                write_inbox_path(outpath);
                                accepted = 1;
                            }
                        }
                        free(data);
                    }
                }
            }
            xcb_disconnect(dc);
        }
        send_xdnd_finished(c, g_win, src, a_finished, a_copy, accepted);
        return 1;
    }
    return 0;
}

xcb_generic_event_t *xcb_poll_for_event(xcb_connection_t *c) {
    static xcb_poll_for_event_fn real_poll = NULL;
    if (!real_poll) real_poll = (xcb_poll_for_event_fn)dlsym(RTLD_NEXT, "xcb_poll_for_event");
    if (!real_poll) return NULL;
    for (;;) {
        xcb_generic_event_t *ev = real_poll(c);
        if (!ev) return NULL;
        if (g_win && c == g_conn && shaped_window_mode()) {
            uint8_t type = ev->response_type & ~0x80u;
            if (type == XCB_BUTTON_PRESS) {
                xcb_button_press_event_t *bp = (xcb_button_press_event_t *)ev;
                if (bp->detail == 1u && bp->event == g_win && bp->same_screen) {
                    g_drag_frame = 1;
                    g_drag_origin_x = (int)bp->root_x - (int)bp->event_x;
                    g_drag_origin_y = (int)bp->root_y - (int)bp->event_y;
                    int edge = 24;
                    g_drag_anchor_left = g_geo_valid && bp->event_x <= edge;
                    g_drag_anchor_top = g_geo_valid && bp->event_y <= edge;
                    if (g_geo_valid && bp->event_y >= g_geo_h - edge) g_drag_anchor_top = 0;
                }
            } else if (type == XCB_BUTTON_RELEASE) {
                xcb_button_release_event_t *br = (xcb_button_release_event_t *)ev;
                if (br->detail == 1u) {
                    g_drag_frame = 0;
                    g_drag_anchor_left = 0;
                    g_drag_anchor_top = 0;
                }
            } else if (type == XCB_MOTION_NOTIFY && g_drag_frame) {
                xcb_motion_notify_event_t *mn = (xcb_motion_notify_event_t *)ev;
                if (!(mn->state & XCB_BUTTON_MASK_1)) {
                    g_drag_frame = 0;
                } else if (mn->event == g_win && mn->same_screen) {
                    // Freeze drag coordinates to the window origin at button press so moving
                    // the window during an edge resize cannot feed back into pointer deltas.
                    long relx = (long)mn->root_x - (long)g_drag_origin_x;
                    long rely = (long)mn->root_y - (long)g_drag_origin_y;
                    if (relx > 32767L) relx = 32767L; else if (relx < -32768L) relx = -32768L;
                    if (rely > 32767L) rely = 32767L; else if (rely < -32768L) rely = -32768L;
                    mn->event_x = (int16_t)relx;
                    mn->event_y = (int16_t)rely;
                }
            }
        }
        if (g_win && c == g_conn && (ev->response_type & ~0x80u) == XCB_CLIENT_MESSAGE) {
            xcb_client_message_event_t *cm = (xcb_client_message_event_t *)ev;
            if (cm->window == g_win && handle_xdnd(c, cm)) {
                free(ev);
                continue;
            }
        }
        if (g_win && c == g_conn && g_hotkey_code != 0 && (ev->response_type & ~0x80u) == XCB_KEY_PRESS) {
            xcb_key_press_event_t *kp = (xcb_key_press_event_t *)ev;
            const uint16_t want = XCB_MOD_MASK_CONTROL | XCB_MOD_MASK_1;
            if (kp->detail == g_hotkey_code && (kp->state & want) == want) {
                activate_summon_window(c);
                free(ev);
                continue;
            }
        }
        return ev;
    }
}

static void apply_notch_shape(xcb_connection_t *c, xcb_window_t w, int width, int height) {
    if (!c || width <= 0 || height <= 0) return;

    xcb_rectangle_t *rects = NULL;
    int count = 0;
    if (width <= 64 && height >= 100) {
        double radius = 24.0;
        if (radius * 2.0 > (double)width) radius = (double)width * 0.5;
        rects = calloc((size_t)height, sizeof(*rects));
        if (!rects) return;
        for (int y = 0; y < height; y++) {
            double inset = 0.0;
            if ((double)y < radius) {
                double dy = radius - ((double)y + 0.5);
                inset = radius - sqrt(radius * radius - dy * dy);
            } else if ((double)y >= (double)height - radius) {
                double dy = radius - ((double)(height - y) - 0.5);
                inset = radius - sqrt(radius * radius - dy * dy);
            }
            int x = (int)ceil(inset);
            if (x < 0) x = 0;
            if (x >= width) continue;
            rects[count].x = (int16_t)x;
            rects[count].y = (int16_t)y;
            rects[count].width = (uint16_t)(width - x);
            rects[count].height = 1;
            count++;
        }
    }
    if (!rects) {
        rects = calloc(1, sizeof(*rects));
        if (!rects) return;
        rects[0].x = 0;
        rects[0].y = 0;
        rects[0].width = (uint16_t)width;
        rects[0].height = (uint16_t)height;
        count = 1;
    }
    if (count > 0) {
        xcb_shape_rectangles(c, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_BOUNDING,
                             XCB_CLIP_ORDERING_UNSORTED, w, 0, 0, count, rects);
        xcb_shape_rectangles(c, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT,
                             XCB_CLIP_ORDERING_UNSORTED, w, 0, 0, count, rects);
        xcb_flush(c);
    }
    free(rects);
}

xcb_void_cookie_t xcb_map_window(xcb_connection_t *c, xcb_window_t w) {
    static xcb_map_window_fn real_map = NULL;
    if (!real_map) real_map = (xcb_map_window_fn)dlsym(RTLD_NEXT, "xcb_map_window");
    if (c) {
        g_conn = c;
        g_win = w;
        register_summon_hotkey(c);
        xcb_atom_t aware = intern_atom(c, "XdndAware");
        if (aware != XCB_ATOM_NONE) {
            uint32_t version = 5u;
            xcb_change_property(c, XCB_PROP_MODE_REPLACE, w, aware, XCB_ATOM_ATOM, 32, 1, &version);
        }
        const char *name = "_MOTIF_WM_HINTS";
        xcb_intern_atom_cookie_t ck = xcb_intern_atom(c, 0, (uint16_t)strlen(name), name);
        xcb_intern_atom_reply_t *rep = xcb_intern_atom_reply(c, ck, NULL);
        if (rep) {
            uint32_t hints[5] = { 2u, 0u, 0u, 0u, 0u };
            xcb_change_property(c, XCB_PROP_MODE_REPLACE, w, rep->atom, rep->atom, 32, 5, hints);
            free(rep);
        }
        xcb_get_geometry_cookie_t gck = xcb_get_geometry(c, w);
        xcb_get_geometry_reply_t *geo = xcb_get_geometry_reply(c, gck, NULL);
        if (geo) {
            g_geo_w = geo->width;
            g_geo_h = geo->height;
            g_geo_x = 0;
            g_geo_y = 0;
            g_geo_valid = 0;
            const xcb_setup_t *setup = xcb_get_setup(c);
            if (setup) {
                g_root = xcb_setup_roots_iterator(setup).data->root;
                xcb_translate_coordinates_cookie_t tck = xcb_translate_coordinates(c, w, g_root, 0, 0);
                xcb_translate_coordinates_reply_t *tr = xcb_translate_coordinates_reply(c, tck, NULL);
                if (tr) {
                    if (tr->same_screen) {
                        g_geo_x = tr->dst_x;
                        g_geo_y = tr->dst_y;
                        g_geo_valid = 1;
                    }
                    free(tr);
                }
            }
            apply_notch_shape(c, w, geo->width, geo->height);
            free(geo);
        }
    }
    return real_map(c, w);
}

xcb_void_cookie_t xcb_configure_window(xcb_connection_t *c, xcb_window_t w,
                                       uint16_t value_mask, const void *value_list) {
    static xcb_configure_window_fn real_configure = NULL;
    if (!real_configure) real_configure = (xcb_configure_window_fn)dlsym(RTLD_NEXT, "xcb_configure_window");
    if (c && w == g_win && g_geo_hold && !g_drag_frame &&
        (value_mask & (XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT)) &&
        !(value_mask & (XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y))) {
        const uint32_t *in = (const uint32_t *)value_list;
        int idx = 0;
        uint32_t pw = g_pending_w, ph = g_pending_h;
        if (value_mask & XCB_CONFIG_WINDOW_WIDTH) pw = in[idx++];
        if (value_mask & XCB_CONFIG_WINDOW_HEIGHT) ph = in[idx++];
        g_pending_w = pw; g_pending_h = ph; g_pending_wn = 1;
        xcb_void_cookie_t dummy;
        dummy.sequence = 0u;
        return dummy;
    }
    uint32_t merged[4] = {0, 0, 0, 0};
    uint16_t mask = value_mask;
    const void *vals = value_list;
    if (c && w == g_win) merge_pending_size(&mask, &vals, merged);
    uint32_t out[4] = {0, 0, 0, 0};
    int x = 0, y = 0, width = 0, height = 0;
    prepare_configure(w, &mask, out, vals, &x, &y, &width, &height);
    xcb_void_cookie_t cookie = real_configure(c, w, mask, out);
    post_configure(c, w, mask, x, y, width, height);
    return cookie;
}

xcb_void_cookie_t xcb_configure_window_checked(xcb_connection_t *c, xcb_window_t w,
                                               uint16_t value_mask, const void *value_list) {
    static xcb_configure_window_checked_fn real_checked = NULL;
    if (!real_checked) real_checked = (xcb_configure_window_checked_fn)dlsym(RTLD_NEXT, "xcb_configure_window_checked");
    uint32_t merged[4] = {0, 0, 0, 0};
    uint16_t mask = value_mask;
    const void *vals = value_list;
    if (c && w == g_win) merge_pending_size(&mask, &vals, merged);
    uint32_t out[4] = {0, 0, 0, 0};
    int x = 0, y = 0, width = 0, height = 0;
    prepare_configure(w, &mask, out, vals, &x, &y, &width, &height);
    xcb_void_cookie_t cookie = real_checked(c, w, mask, out);
    post_configure(c, w, mask, x, y, width, height);
    return cookie;
}

// Shape an arbitrary rounded-left, flush-right region of the fixed full-size window.
// The Blood app drives this through a private title protocol handled by xcb_change_property.
static void apply_region_shape(xcb_connection_t *c, xcb_window_t w,
                               int x, int y, int width, int height, int radius) {
    if (!c || width <= 0 || height <= 0) return;
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (width <= 0 || height <= 0) return;
    int maxr = height / 2;
    if (radius > maxr) radius = maxr;
    if (radius < 0) radius = 0;
    xcb_rectangle_t *rects = calloc((size_t)(radius * 2 + 2), sizeof(*rects));
    if (!rects) return;
    int count = 0;
    if (radius > 0) {
        for (int row = 0; row < radius; row++) {
            double dy = (double)radius - ((double)row + 0.5);
            double sq = (double)radius * (double)radius - dy * dy;
            double inset = (double)radius - sqrt(sq > 0.0 ? sq : 0.0);
            int dx = (int)ceil(inset);
            if (dx < 0) dx = 0;
            if (dx < width) {
                rects[count++] = (xcb_rectangle_t){ (int16_t)(x + dx), (int16_t)(y + row), (uint16_t)(width - dx), 1u };
                rects[count++] = (xcb_rectangle_t){ (int16_t)(x + dx), (int16_t)(y + height - 1 - row), (uint16_t)(width - dx), 1u };
            }
        }
        int interior = height - 2 * radius;
        if (interior > 0) {
            rects[count++] = (xcb_rectangle_t){ (int16_t)x, (int16_t)(y + radius), (uint16_t)width, (uint16_t)interior };
        }
    } else {
        rects[count++] = (xcb_rectangle_t){ (int16_t)x, (int16_t)y, (uint16_t)width, (uint16_t)height };
    }
    if (count > 0) {
        xcb_shape_rectangles(c, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_BOUNDING,
                             XCB_CLIP_ORDERING_UNSORTED, w, 0, 0, (uint32_t)count, rects);
        xcb_shape_rectangles(c, XCB_SHAPE_SO_SET, XCB_SHAPE_SK_INPUT,
                             XCB_CLIP_ORDERING_UNSORTED, w, 0, 0, (uint32_t)count, rects);
        xcb_flush(c);
    }
    free(rects);
}

xcb_void_cookie_t xcb_change_property(xcb_connection_t *c, uint8_t mode, xcb_window_t w,
                                      xcb_atom_t property, xcb_atom_t type, uint8_t format,
                                      uint32_t data_len, const void *data) {
    static xcb_change_property_fn real_change = NULL;
    if (!real_change) real_change = (xcb_change_property_fn)dlsym(RTLD_NEXT, "xcb_change_property");
    if (c && format == 8u && data && data_len >= 5u && memcmp(data, "ACMIN", 5u) == 0) {
        request_native_minimize(c, w ? w : g_win);
        xcb_void_cookie_t dummy;
        dummy.sequence = 0u;
        return dummy;
    }
    if (c && format == 8u && data && data_len >= 9u && memcmp(data, "ACCURSOR ", 9u) == 0) {
        char buf[32];
        size_t n = data_len < sizeof(buf) - 1 ? (size_t)data_len : sizeof(buf) - 1;
        memcpy(buf, data, n);
        buf[n] = '\0';
        int kind = 0;
        if (sscanf(buf, "ACCURSOR %d", &kind) == 1) {
            apply_cursor_kind(c, w ? w : g_win, kind);
        }
        xcb_void_cookie_t dummy;
        dummy.sequence = 0u;
        return dummy;
    }
    if (c && format == 8u && data && data_len >= 9u && memcmp(data, "ACSPRING ", 9u) == 0) {
        char buf[32];
        size_t n = data_len < sizeof(buf) - 1 ? (size_t)data_len : sizeof(buf) - 1;
        memcpy(buf, data, n);
        buf[n] = '\0';
        int on = 0;
        if (sscanf(buf, "ACSPRING %d", &on) == 1) {
            g_geo_hold = on != 0;
            if (!g_geo_hold) flush_pending_size(c);
        }
        xcb_void_cookie_t dummy;
        dummy.sequence = 0u;
        return dummy;
    }
    if (c && format == 8u && data && data_len >= 8u && memcmp(data, "ACFRAME ", 8u) == 0) {
        char buf[128];
        size_t n = data_len < sizeof(buf) - 1 ? (size_t)data_len : sizeof(buf) - 1;
        memcpy(buf, data, n);
        buf[n] = '\0';
        int wx = 0, wy = 0, x = 0, y = 0, ww = 0, hh = 0, rr = 0;
        if (sscanf(buf, "ACFRAME %d %d %d %d %d %d %d", &wx, &wy, &x, &y, &ww, &hh, &rr) == 7) {
            if (strcmp(buf, g_last_shape_cmd) != 0) {
                snprintf(g_last_shape_cmd, sizeof(g_last_shape_cmd), "%s", buf);
                xcb_window_t target = w ? w : g_win;
                uint32_t move[2] = { (uint32_t)(int32_t)wx, (uint32_t)(int32_t)wy };
                xcb_configure_window(c, target, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y, move);
                apply_region_shape(c, target, x, y, ww, hh, rr);
            }
            xcb_void_cookie_t dummy;
            dummy.sequence = 0u;
            return dummy;
        }
    }
    if (c && format == 8u && data && data_len >= 8u && memcmp(data, "ACSHAPE ", 8u) == 0) {
        char buf[128];
        size_t n = data_len < sizeof(buf) - 1 ? (size_t)data_len : sizeof(buf) - 1;
        memcpy(buf, data, n);
        buf[n] = '\0';
        int x = 0, y = 0, ww = 0, hh = 0, rr = 0;
        if (sscanf(buf, "ACSHAPE %d %d %d %d %d", &x, &y, &ww, &hh, &rr) == 5) {
            if (strcmp(buf, g_last_shape_cmd) != 0) {
                snprintf(g_last_shape_cmd, sizeof(g_last_shape_cmd), "%s", buf);
                apply_region_shape(c, w ? w : g_win, x, y, ww, hh, rr);
            }
            xcb_void_cookie_t dummy;
            dummy.sequence = 0u;
            return dummy;
        }
    }
    return real_change(c, mode, w, property, type, format, data_len, data);
}
