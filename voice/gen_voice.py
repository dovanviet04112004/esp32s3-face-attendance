"""Speak the kiosk's voice prompts with KhanhTTS-OmniVoice and write them as clips audio_task plays.

Runs in the image of voice/ (KEHOACH 6.2.8). The vi thanks take is designed from VOICE and every
other clip clones it, so the kiosk speaks in one voice; every clip comes out 16 kHz 16-bit mono,
trimmed, faded and peaking at half scale like the beep.
"""

from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
import soundfile as sf
import soxr
import torch
from huggingface_hub import snapshot_download

MODEL = "kjanh/KhanhTTS-OmniVoice@20d056b8ea5d8d578b4cbaf1f703012fa3798a84"
VOICE = "female, young adult, moderate pitch"
REFERENCE = ("thanks", "vi")  # the designed take the other clips clone
TTS_HZ = 24000
CLIP_HZ = 16000
PEAK = 0.5  # the beep's level, inside rail 1 (KEHOACH 2.5)
QUIET_DB = -40.0  # a 10 ms frame this far under the loudest one is silence
LEAD_S = 0.03
TAIL_S = 0.12  # room for the last syllable to die away
FADE_S = 0.005
PHRASES = {
    "thanks": {"vi": "Xin cảm ơn.", "en": "Thank you."},
    "look_ahead": {"vi": "Nhìn thẳng vào camera.", "en": "Look at the camera."},
    "turn_left": {"vi": "Quay nhẹ sang trái.", "en": "Turn slightly to the left."},
    "turn_right": {"vi": "Quay nhẹ sang phải.", "en": "Turn slightly to the right."},
    "saved": {"vi": "Đã lưu khuôn mặt.", "en": "Your face has been saved."},
    "hello": {"vi": "Xin chào,", "en": "Hello,"},
    "added": {"vi": "Đã thêm,"},  # Zipformer cannot hear an English take
}
# Seconds and seed of each kept take: heard word for word, near the reference voice (KEHOACH 6.2.8).
TAKES = {
    ("thanks", "vi"): (0.99, 0),
    ("thanks", "en"): (0.80, 3),
    ("look_ahead", "vi"): (1.17, 0),
    ("look_ahead", "en"): (1.65, 2),
    ("turn_left", "vi"): (1.14, 1),
    ("turn_left", "en"): (1.46, 1),
    ("turn_right", "vi"): (1.14, 0),
    ("turn_right", "en"): (1.46, 0),
    ("saved", "vi"): (1.14, 1),
    ("saved", "en"): (1.30, 2),
    ("hello", "vi"): (0.55, 0),
    ("hello", "en"): (0.55, 0),
    ("added", "vi"): (0.65, 2),
}


def shaped(audio: np.ndarray) -> np.ndarray:
    """The take at CLIP_HZ, cut to its voiced span plus margins, faded and set to PEAK."""
    x = soxr.resample(audio.astype(np.float32), TTS_HZ, CLIP_HZ, quality="VHQ")
    frame = CLIP_HZ // 100
    n = len(x) // frame
    rms = np.sqrt(np.mean(x[: n * frame].reshape(n, frame) ** 2, axis=1) + 1e-12)
    loud = np.flatnonzero(20 * np.log10(rms / rms.max()) > QUIET_DB)
    start = max(0, loud[0] * frame - int(LEAD_S * CLIP_HZ))
    end = min(len(x), (loud[-1] + 1) * frame + int(TAIL_S * CLIP_HZ))
    x = x[start:end].copy()
    ramp = int(FADE_S * CLIP_HZ)
    edge = 0.5 - 0.5 * np.cos(np.linspace(0.0, np.pi, ramp, dtype=np.float32))
    x[:ramp] *= edge
    x[-ramp:] *= edge[::-1]
    return x * (PEAK / np.max(np.abs(x)))


def load_model():
    """OmniVoice at the pinned revision, half precision on the first GPU."""
    from omnivoice import OmniVoice

    repo, revision = MODEL.split("@")
    return OmniVoice.from_pretrained(
        snapshot_download(repo, revision=revision, ignore_patterns=["*.pkl"]),
        device_map="cuda:0",
        dtype=torch.float16,
    )


def spoken(model, text: str, language: str, seconds: float, seed: int, **voice) -> np.ndarray:
    """One take of text at TTS_HZ, as long as seconds asks."""
    torch.manual_seed(seed)
    # Left to itself the model pads a short line out and fills it by reading VOICE aloud.
    audio = model.generate(text=[text], language=language, duration=[seconds], **voice)[0]
    return np.asarray(audio, dtype=np.float32)


def reference_voice(model):
    """The designed take every other clip clones, and the prompt that clones it."""
    name, language = REFERENCE
    seconds, seed = TAKES[REFERENCE]
    text = PHRASES[name][language]
    reference = spoken(model, text, language, seconds, seed, instruct=[VOICE])
    clone = model.create_voice_clone_prompt(
        ref_audio=(torch.from_numpy(reference)[None], TTS_HZ), ref_text=text
    )
    return reference, clone


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--out", type=Path, required=True, help="firmware/assets/sounds, where {vi,en}/ go"
    )
    parser.add_argument(
        "--seed", type=int, default=None, help="one seed for every cloned clip, to audition"
    )
    args = parser.parse_args(argv)

    model = load_model()

    def take(name: str, language: str, seed: int, **voice) -> np.ndarray:
        seconds, _ = TAKES[(name, language)]
        return spoken(model, PHRASES[name][language], language, seconds, seed, **voice)

    reference, clone = reference_voice(model)
    for name, said in PHRASES.items():
        for language in said:
            seed = TAKES[(name, language)][1]
            if (name, language) == REFERENCE:
                audio = reference
            else:
                seed = args.seed if args.seed is not None else seed
                audio = take(name, language, seed, voice_clone_prompt=[clone])
            clip = shaped(audio)
            path = args.out / language / f"{name}.wav"
            path.parent.mkdir(parents=True, exist_ok=True)
            sf.write(path, clip, CLIP_HZ, subtype="PCM_16")
            length_s = len(clip) / CLIP_HZ
            print(f"{language}/{name}.wav seed {seed}: {length_s:.2f} s, {path.stat().st_size} B")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
