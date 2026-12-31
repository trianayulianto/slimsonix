#include "ytmmode.h"

#include <stdatomic.h>

#include "src/system/core/config.h"

// Written by the GUI thread and by ytmpage's worker, read by the audio thread.
static atomic_bool chosen = true;
static atomic_bool active = true;

void ytmmode_init(void) {
	chosen = config_get_bool("ytmusic", "direct", true);
	active = chosen;
}

bool ytmmode_direct_chosen(void) { return chosen; }

void ytmmode_choose(bool direct) {
	chosen = direct;
	config_set_bool("ytmusic", "direct", direct);
	config_save();
}

bool ytmmode_direct(void) { return active; }

void ytmmode_activate(bool direct) { active = direct; }
