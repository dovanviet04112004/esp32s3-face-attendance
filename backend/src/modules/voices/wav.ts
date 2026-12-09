// STORAGE_SOUND_CAP_BYTES of firmware storage_format.h: a larger file audio_task refuses (KEHOACH 7.8).
export const VOICE_CLIP_MAX_BYTES = 128 * 1024;
const CLIP_HZ = 16000;
const PCM = 1;
const MONO = 1;
const BITS = 16;
const FMT_MIN_BYTES = 16;
const CHUNK_HEAD = 8;

export const WAV = "audio/wav";

/** Whether a file is the clip a kiosk plays: RIFF WAVE, PCM, 16 kHz, mono, 16-bit, with samples. */
export function playableClip(file: Buffer): boolean {
  if (file.length < 12 || file.length > VOICE_CLIP_MAX_BYTES) {
    return false;
  }
  if (file.toString("ascii", 0, 4) !== "RIFF" || file.toString("ascii", 8, 12) !== "WAVE") {
    return false;
  }
  let format = false;
  for (let at = 12; at + CHUNK_HEAD <= file.length; ) {
    const id = file.toString("ascii", at, at + 4);
    const size = file.readUInt32LE(at + 4);
    const body = at + CHUNK_HEAD;
    if (size > file.length - body) {
      return false;
    }
    if (id === "fmt ") {
      format =
        size >= FMT_MIN_BYTES &&
        file.readUInt16LE(body) === PCM &&
        file.readUInt16LE(body + 2) === MONO &&
        file.readUInt32LE(body + 4) === CLIP_HZ &&
        file.readUInt16LE(body + 14) === BITS;
    } else if (id === "data") {
      return format && size >= 2;
    }
    at = body + size + (size & 1);
  }
  return false;
}
