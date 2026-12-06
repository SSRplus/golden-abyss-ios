/* audio_pace.h -- how far ahead of the device an output port's queue is kept (window.c audio_output).
 *
 * The pacing returns to the game once the port's queue holds at most `margin` bytes beyond the A/V-sync
 * delay it keeps queued; below that delay the queue is topped up with silence (a gap in the sound). The
 * device takes its buffer from the queue in one piece -- its real size, not the size asked for (Windows'
 * shared mode: 480 frames, 10 ms, for a request of 256) -- so a margin smaller than one device buffer lets
 * every pull drop the queue under the delay: with a game's 256-sample buffers (5.3 ms) that was ~50
 * silence inserts a second, a constant crackle, while 1024-sample buffers (21 ms) stayed clean.
 * The margin: `depth` of the game's buffers, and at least one device buffer plus one game buffer. */
#ifndef RECOMP_AUDIO_PACE_H
#define RECOMP_AUDIO_PACE_H
static inline int audio_pace_margin(int depth, int buffer_bytes, int device_bytes) {
	int m = depth * buffer_bytes;
	if (m < device_bytes + buffer_bytes) m = device_bytes + buffer_bytes;
	return m;
}
/* Optional jitter reserve for titles that miss producer deadlines. SDL pulls a whole device
 * buffer at once. Keep at least three pulls or the requested minimum, in the port's own bytes. */
static inline int audio_pace_reserve(int margin, int device_bytes, int minimum_bytes) {
	if (!minimum_bytes) return margin;
	if (margin < 3 * device_bytes) margin = 3 * device_bytes;
	return margin < minimum_bytes ? minimum_bytes : margin;
}
/* With a reserve, a late producer can spend it without splicing silence into queued PCM.
 * Prime again when the queue is empty; stable rate playback refills the reserve as calls resume. */
static inline int audio_pace_padding(int queued, int delay, int frame_bytes, int use_reserve) {
	return queued >= 0 && queued < delay && (!use_reserve || queued == 0)
		       ? (delay - queued) / frame_bytes * frame_bytes : 0;
}
#endif
