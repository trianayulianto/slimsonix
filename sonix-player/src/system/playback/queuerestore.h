#ifndef QUEUERESTORE_H
#define QUEUERESTORE_H

#include <stdbool.h>

// What becomes of a saved queue whose files are not all there any more.
//
// The queue on disk outlives the files it names: a track was deleted, the card
// was filled again, or the path belongs to a service an earlier build had. The
// saved rows are left as they are; these functions only decide what of them is
// loaded. Whether a file is there is the caller's question to answer, so the
// decision can be tested without a card.

// Takes the entries `usable` refuses out of `paths`, in place: the rest close
// up in their own order and the refused strings are freed. Returns how many are
// left.
//
// `start`, if given, is an index into the list and is carried along: it stays on
// its entry, or moves to the next one left after it, or to the last one left.
// `slots`, if given, holds the place each entry has in a longer queue; the
// places after a dropped entry move up by one. A negative slot means none.
int queuerestore_filter(char **paths, int *slots, int count, int *start, bool (*usable)(const char *path));

// The entry to come up on when the remembered track is gone: `start` itself if
// `usable` accepts it, else the nearest one after it, else the nearest one
// before. -1 when there is none. At most `reach` entries are looked at each way,
// because asking about one can cost a database read and a stat on the card.
int queuerestore_start(int count, int start, int reach, bool (*usable)(int index, void *user), void *user);

#endif /* QUEUERESTORE_H */
