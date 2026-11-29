/*
 * tasti - manda tasti finti a Weston con il plugin di test (weston_test,
 * tests/test-plugin.so), per provare la scrivania sul PC.
 *
 *   tasti giu CODICE | su CODICE | premi CODICE | attendi MS |
 *         togli tastiera | metti tastiera ...
 *
 * CODICE e' quello di linux/input-event-codes.h (KEY_*).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include "weston-test-client-protocol.h"

static struct weston_test *test;

static void globale(void *data, struct wl_registry *r, uint32_t nome,
		    const char *interfaccia, uint32_t versione)
{
	if (strcmp(interfaccia, "weston_test") == 0)
		test = wl_registry_bind(r, nome, &weston_test_interface, 1);
}

static void globale_via(void *data, struct wl_registry *r, uint32_t nome)
{
}

static const struct wl_registry_listener ascolta = { globale, globale_via };

static void tasto(struct wl_display *d, unsigned codice, unsigned stato)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	weston_test_send_key(test, 0, (uint32_t)t.tv_sec,
			     (uint32_t)t.tv_nsec, codice, stato);
	wl_display_roundtrip(d);
}

int main(int argc, char **argv)
{
	struct wl_display *d = wl_display_connect(NULL);
	int i;

	if (!d) {
		fprintf(stderr, "tasti: niente display\n");
		return 1;
	}
	wl_registry_add_listener(wl_display_get_registry(d), &ascolta, NULL);
	wl_display_roundtrip(d);
	if (!test) {
		fprintf(stderr, "tasti: niente weston_test\n");
		return 1;
	}
	for (i = 1; i + 1 < argc; i += 2) {
		const char *c = argv[i], *v = argv[i + 1];

		if (!strcmp(c, "giu"))
			tasto(d, atoi(v), 1);
		else if (!strcmp(c, "su"))
			tasto(d, atoi(v), 0);
		else if (!strcmp(c, "premi")) {
			tasto(d, atoi(v), 1);
			usleep(30000);
			tasto(d, atoi(v), 0);
		} else if (!strcmp(c, "attendi"))
			usleep(atoi(v) * 1000);
		else if (!strcmp(c, "togli")) {
			weston_test_device_release(test, v);
			wl_display_roundtrip(d);
		} else if (!strcmp(c, "metti")) {
			weston_test_device_add(test, v);
			wl_display_roundtrip(d);
		}
		usleep(80000);
	}
	wl_display_disconnect(d);
	return 0;
}
