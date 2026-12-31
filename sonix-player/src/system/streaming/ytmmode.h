#ifndef YTMMODE_H
#define YTMMODE_H

#include <stdbool.h>

// How YouTube Music audio reaches the decoder.
//
// Direct plays from a RAM ring and writes no audio to the card; Cached downloads
// each track to the card and prefetches the ones after it.
//
// Two values, because a choice made while a track plays must not touch that
// track: its decoder, its seek and its place in the queue all belong to the way
// it was opened. The settings page changes the choice. The mode in force follows
// it only when ytmpage starts a new queue, with playback stopped.

// Reads the choice and puts it in force. Once at startup, after config_init().
void ytmmode_init(void);

// The user's choice, saved at once.
bool ytmmode_direct_chosen(void);
void ytmmode_choose(bool direct);

// The mode of the current queue. Any thread.
bool ytmmode_direct(void);
void ytmmode_activate(bool direct);

#endif /* YTMMODE_H */
