#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/system/core/utils.h"
#include <unistd.h>

// A player's settings are a handful of short strings, so a fixed table keeps
// the whole thing allocation-free, which matters more on a device with ten
// megabytes free than an unbounded number of entries would.
//
// A full table is not an error anybody sees: config_set() drops every further
// key with only a line in the log, and the symptom is a setting that will not
// stick -- the switch moves, the value is never stored, and the getter keeps
// returning its default. So the size is counted rather than guessed: 126 keys
// written as literals in the source, plus band0..9 for the equaliser and v0..9
// for MSEB, is about 146 fixed entries, so 384 leaves room to spare.
#define CONFIG_MAX_ENTRIES 384

#define CONFIG_SECTION_LEN 32
#define CONFIG_KEY_LEN 32
// Most settings are short, but service API keys commonly exceed 128 bytes
// (Audiobookshelf JWT keys are typically a little over 200). Keeping the
// fixed table at 256 supports those without introducing heap ownership into
// the configuration layer; across the main table this costs 48 KiB.
#define CONFIG_VALUE_LEN 256

typedef struct {
	char section[CONFIG_SECTION_LEN];
	char key[CONFIG_KEY_LEN];
	char value[CONFIG_VALUE_LEN];
} config_entry_t;

static config_entry_t entries[CONFIG_MAX_ENTRIES];
static int count;
static char file_path[512];
static bool dirty;

const char *config_path(void) { return file_path[0] ? file_path : NULL; }

// Trims leading and trailing whitespace in place, returning the new start.

static config_entry_t *find(const char *section, const char *key) {
	for (int i = 0; i < count; i++) {
		if (strcmp(entries[i].section, section) == 0 && strcmp(entries[i].key, key) == 0) {
			return &entries[i];
		}
	}
	return NULL;
}

bool config_init(const char *path) {
	count = 0;
	dirty = false;
	file_path[0] = '\0';

	if (!path || !path[0]) {
		return false;
	}
	snprintf(file_path, sizeof(file_path), "%s", path);

	FILE *f = fopen(file_path, "r");
	if (!f) {
		printf("config: %s not there yet, starting from defaults\n", file_path);
		return false;
	}

	char line[256];
	char section[CONFIG_SECTION_LEN] = "";

	while (fgets(line, sizeof(line), f)) {
		char *text = utils_str_trim(line);

		if (text[0] == '\0' || text[0] == '#' || text[0] == ';') {
			continue; // blank or comment
		}

		if (text[0] == '[') {
			char *close = strchr(text, ']');
			if (close) {
				*close = '\0';
				snprintf(section, sizeof(section), "%s", utils_str_trim(text + 1));
			}
			continue;
		}

		char *equals = strchr(text, '=');
		if (!equals) {
			continue; // not a key/value line; ignore rather than fail the load
		}

		*equals = '\0';
		config_set(section, utils_str_trim(text), utils_str_trim(equals + 1));
	}

	fclose(f);
	dirty = false; // what was just read is by definition already on disk

	printf("config: loaded %d settings from %s\n", count, file_path);
	return true;
}

const char *config_get(const char *section, const char *key, const char *fallback) {
	config_entry_t *entry = find(section, key);
	return entry ? entry->value : fallback;
}

long config_get_int(const char *section, const char *key, long fallback) {
	const char *value = config_get(section, key, NULL);
	if (!value || !value[0]) {
		return fallback;
	}

	char *end = NULL;
	long parsed = strtol(value, &end, 10);
	return (end && end != value) ? parsed : fallback;
}

void config_set(const char *section, const char *key, const char *value) {
	if (!section || !key || !value) {
		return;
	}

	config_entry_t *entry = find(section, key);
	if (entry) {
		if (strcmp(entry->value, value) == 0) {
			return; // unchanged: not worth a write
		}
		snprintf(entry->value, sizeof(entry->value), "%s", value);
		dirty = true;
		return;
	}

	if (count >= CONFIG_MAX_ENTRIES) {
		fprintf(stderr, "config: no room for %s/%s\n", section, key);
		return;
	}

	entry = &entries[count++];
	snprintf(entry->section, sizeof(entry->section), "%s", section);
	snprintf(entry->key, sizeof(entry->key), "%s", key);
	snprintf(entry->value, sizeof(entry->value), "%s", value);
	dirty = true;
}

void config_set_int(const char *section, const char *key, long value) {
	char text[32];
	snprintf(text, sizeof(text), "%ld", value);
	config_set(section, key, text);
}

bool config_get_bool(const char *section, const char *key, bool fallback) {
	const char *value = config_get(section, key, NULL);
	if (!value || !value[0]) {
		return fallback;
	}

	return value[0] == '1' || value[0] == 't' || value[0] == 'T' || value[0] == 'y' || value[0] == 'Y';
}

void config_set_bool(const char *section, const char *key, bool value) {
	config_set(section, key, value ? "1" : "0");
}

bool config_save(void) {
	if (!file_path[0] || !dirty) {
		return true;
	}

	// Write beside the real file and rename over it. Rename is atomic, so a power
	// cut leaves either the old settings or the new ones, never half a file,
	// which on the next boot would read as no settings at all.
	char temp[560];
	snprintf(temp, sizeof(temp), "%s.tmp", file_path);

	FILE *f = fopen(temp, "w");
	if (!f) {
		fprintf(stderr, "config: cannot write %s: keeping settings in memory only\n", temp);
		return false;
	}

	fprintf(f, "# sonix_player settings. Rewritten by the player; hand edits are read back.\n");

	// Grouped by section, in the order the sections first appear.
	for (int i = 0; i < count; i++) {
		bool section_started = false;
		for (int j = 0; j < i; j++) {
			if (strcmp(entries[j].section, entries[i].section) == 0) {
				section_started = true;
				break;
			}
		}
		if (section_started) {
			continue;
		}

		fprintf(f, "\n[%s]\n", entries[i].section);
		for (int j = i; j < count; j++) {
			if (strcmp(entries[j].section, entries[i].section) == 0) {
				fprintf(f, "%s = %s\n", entries[j].key, entries[j].value);
			}
		}
	}

	bool ok = (fflush(f) == 0);
	fclose(f);

	if (!ok || rename(temp, file_path) != 0) {
		unlink(temp);
		fprintf(stderr, "config: could not replace %s\n", file_path);
		return false;
	}

	dirty = false;
	return true;
}
