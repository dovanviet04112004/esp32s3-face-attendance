"""Speak the names the api asks for in the kiosk's voice and hand the clips back (KEHOACH 7.8).

Takes one name at a time from POST /voices/claim, speaks it in the voice gen_voice.py clones,
keeps the first take the Zipformer of ASR_ARCHIVE hears word for word and PUTs it; when none is
heard right it reports the failure. VOICE_API_URL and VOICE_WORKER_TOKEN come from the environment.
"""

from __future__ import annotations

import argparse
import gc
import hashlib
import io
import json
import os
import re
import sys
import tarfile
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

import numpy as np
import sherpa_onnx
import soundfile as sf
import torch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_voice

# The pins of asr_service in esp-sr's ml/configs/common/tts.yaml: one model hears for both repos.
ASR_ARCHIVE = "sherpa-onnx-zipformer-vi-30M-int8-2026-02-09"
ASR_URL = (
    f"https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/{ASR_ARCHIVE}.tar.bz2"
)
ASR_ARCHIVE_SHA256 = "da8b637947091829d7ee9eda23da2a4ec7caa399233a3f4e34eb719fb2ea6b9b"
ASR_FILES = {
    "encoder.int8.onnx": "8ef5286dd427eb108055c2ddc1982aa31e544706072d5ea228729292dacade68",
    "decoder.onnx": "cf2aa385b82c9d5d40cd29c3188af52d0249b3b78f0d4b7eb84ad502d50c7e7f",
    "joiner.int8.onnx": "7311d2e17b810ecea515d79c71cc4668af8759256a06fa01d27047772320c821",
    "tokens.txt": "ca8171f8bbd516c050b627582f2125c8f5f1f6ed967ab41b0fa9aae2cf61b492",
}
ASR_THREADS = 4
ASR_FEATURE_DIM = 80
DOWNLOAD_TIMEOUT_S = 120
LANGUAGE = "vi"
TAKE_TRIES = 4
SECONDS_PER_SYLLABLE = 0.28  # the length rule the TAKES of gen_voice.py sit around
PAD_S = 0.15
IDLE_S = 10
RELEASE_AFTER_S = 300  # the 4 GB card also trains models (KEHOACH 7.8)
RETRY_S = 30
HTTP_TIMEOUT_S = 30
REASON_MAX_LEN = 200  # the width of EmployeeVoice.error
PUNCTUATION = re.compile(r"[^\w\s]")


def said(text: str) -> str:
    """Text as two hearings of it are compared: NFC, lower case, no punctuation."""
    return " ".join(PUNCTUATION.sub(" ", unicodedata.normalize("NFC", text).lower()).split())


def sha256_of(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def pinned(folder: Path) -> bool:
    return all((folder / n).is_file() and sha256_of(folder / n) == h for n, h in ASR_FILES.items())


def asr_folder(cache: Path) -> Path:
    """The Zipformer's files under cache, fetched the first time; raises on a pin mismatch."""
    folder = cache / ASR_ARCHIVE
    if pinned(folder):
        return folder
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / f"{ASR_ARCHIVE}.tar.bz2.part"
    print(f"fetching {ASR_URL}", flush=True)
    with (
        urllib.request.urlopen(ASR_URL, timeout=DOWNLOAD_TIMEOUT_S) as answer,
        archive.open("wb") as f,
    ):
        for block in iter(lambda: answer.read(1 << 20), b""):
            f.write(block)
    if sha256_of(archive) != ASR_ARCHIVE_SHA256:
        archive.unlink()
        raise ValueError(f"{ASR_URL} differs from its pinned sha256")
    wanted = {f"{ASR_ARCHIVE}/{name}" for name in ASR_FILES}
    with tarfile.open(archive, "r:bz2") as tar:
        tar.extractall(cache, members=[m for m in tar if m.name in wanted], filter="data")
    archive.unlink()
    if not pinned(folder):
        raise ValueError(f"{folder} differs from the pinned sha256 of its files")
    return folder


def load_asr(folder: Path) -> sherpa_onnx.OfflineRecognizer:
    return sherpa_onnx.OfflineRecognizer.from_transducer(
        encoder=str(folder / "encoder.int8.onnx"),
        decoder=str(folder / "decoder.onnx"),
        joiner=str(folder / "joiner.int8.onnx"),
        tokens=str(folder / "tokens.txt"),
        num_threads=ASR_THREADS,
        sample_rate=gen_voice.CLIP_HZ,
        feature_dim=ASR_FEATURE_DIM,
        decoding_method="modified_beam_search",
    )


def heard(asr: sherpa_onnx.OfflineRecognizer, audio: np.ndarray, rate_hz: int) -> str:
    """What the Zipformer hears in audio, as said() writes it."""
    stream = asr.create_stream()
    stream.accept_waveform(rate_hz, audio.astype(np.float32))
    asr.decode_stream(stream)
    return said(stream.result.text)


class Api:
    """The worker's three routes, with the token on every call."""

    def __init__(self, base: str, token: str) -> None:
        self.base = base.rstrip("/")
        self.token = token

    def call(self, method: str, path: str, body: bytes | None = None, kind: str | None = None):
        headers = {"Authorization": f"Bearer {self.token}"}
        if kind is not None:
            headers["Content-Type"] = kind
        ask = urllib.request.Request(self.base + path, data=body, method=method, headers=headers)
        try:
            with urllib.request.urlopen(ask, timeout=HTTP_TIMEOUT_S) as answer:
                return answer.status, answer.read()
        except urllib.error.HTTPError as refused:
            return refused.code, refused.read()

    def claim(self) -> dict | None:
        status, body = self.call("POST", "/voices/claim")
        if status == 204:
            return None
        if status != 200:
            raise RuntimeError(f"claim answered {status}: {body[:200]!r}")
        return json.loads(body)

    def deliver(self, job: dict, clip: bytes) -> int:
        claim = urllib.parse.quote(job["claimId"])
        path = f"/voices/{job['employeeId']}?claimId={claim}"
        return self.call("PUT", path, clip, "audio/wav")[0]

    def fail(self, job: dict, reason: str) -> int:
        body = json.dumps({"claimId": job["claimId"], "reason": reason[:REASON_MAX_LEN]}).encode()
        return self.call("POST", f"/voices/{job['employeeId']}/failed", body, "application/json")[0]


class Voice:
    """OmniVoice and its clone prompt, loaded for a name and let go after RELEASE_AFTER_S idle."""

    def __init__(self) -> None:
        self.model = None
        self.clone = None
        self.used_at = 0.0

    def take(self):
        if self.model is None:
            self.model = gen_voice.load_model()
            _, self.clone = gen_voice.reference_voice(self.model)
        self.used_at = time.monotonic()
        return self.model, self.clone

    def release_if_idle(self) -> None:
        if self.model is not None and time.monotonic() - self.used_at > RELEASE_AFTER_S:
            self.model = self.clone = None
            gc.collect()
            torch.cuda.empty_cache()
            print("idle, GPU memory released", flush=True)


def speak(voice: Voice, asr, text: str) -> tuple[bytes | None, str]:
    """A WAV of text heard back word for word, or None and what was heard instead."""
    model, clone = voice.take()
    seconds = SECONDS_PER_SYLLABLE * len(text.split()) + PAD_S
    misheard = []
    for seed in range(TAKE_TRIES):
        audio = gen_voice.spoken(
            model, f"{text}.", LANGUAGE, seconds, seed, voice_clone_prompt=[clone]
        )
        clip = gen_voice.shaped(audio)
        got = heard(asr, clip, gen_voice.CLIP_HZ)
        if got == said(text):
            out = io.BytesIO()
            sf.write(out, clip, gen_voice.CLIP_HZ, subtype="PCM_16", format="WAV")
            return out.getvalue(), f"seed {seed}, {len(clip) / gen_voice.CLIP_HZ:.2f} s"
        misheard.append(got)
    return None, "heard " + " | ".join(misheard)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--once", action="store_true", help="stop once no name is waiting")
    parser.add_argument(
        "--asr-cache", type=Path, required=True, help="folder that keeps the unpacked Zipformer"
    )
    args = parser.parse_args(argv)
    base = os.environ.get("VOICE_API_URL", "")
    token = os.environ.get("VOICE_WORKER_TOKEN", "")
    if not base or not token:
        sys.exit("set VOICE_API_URL and VOICE_WORKER_TOKEN in voice/.env")
    api = Api(base, token)
    asr = load_asr(asr_folder(args.asr_cache))
    voice = Voice()
    print(f"ready, asking {api.base}", flush=True)
    while True:
        try:
            job = api.claim()
        except (OSError, RuntimeError) as lost:
            print(f"api not answering: {lost}; again in {RETRY_S} s", flush=True)
            time.sleep(RETRY_S)
            continue
        if job is None:
            if args.once:
                return 0
            voice.release_if_idle()
            time.sleep(IDLE_S)
            continue
        clip, note = speak(voice, asr, job["text"])
        try:
            status = api.deliver(job, clip) if clip else api.fail(job, note)
        except OSError as lost:
            # The claim lapses and the name comes back, so nothing is lost by waiting.
            print(f"api not answering: {lost}; again in {RETRY_S} s", flush=True)
            time.sleep(RETRY_S)
            continue
        done = "kept" if clip else "failed"
        print(f"{job['employeeId']} {job['text']!r}: {done}, {note}, api {status}", flush=True)


if __name__ == "__main__":
    raise SystemExit(main())
