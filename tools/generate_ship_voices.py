#!/usr/bin/env python3
"""Speaks the answers of the ships to orders and writes them to data/Sounds/Voices.

Every type of ship has lines of its own and several speakers. The files are called
<ship><speaker>/<order><line>.ogg, all counted from 1. The numbers of speakers and lines
have to match src/audio/SoundLibrary.cpp; a test compares them.

Needs ffmpeg, `pip install "sherpa-onnx<1.13" numpy scipy`, and the unpacked archives
  vits-piper-en_US-libritts_r-medium      (the speakers, CC BY 4.0)
  sherpa-onnx-whisper-base.en             (checks that the lines can be understood)
from https://github.com/k2-fsa/sherpa-onnx/releases

  python3 tools/generate_ship_voices.py <folder of the speakers> <folder of whisper> [ship ...]
"""
import pathlib
import re
import subprocess
import sys

import numpy as np
import sherpa_onnx
from scipy.signal import butter, resample_poly, sosfilt

OUTPUT = pathlib.Path(__file__).resolve().parent.parent / "data/Sounds/Voices"
ATTEMPTS = 12

# Speakers are numbers of the voice model. The band is what the radio lets through, in Hz.
# The lines are short, because an answer has to be over before the next order.
SHIPS = {
    "scout": {
        "speakers": [102, 30], "speed": 1.25, "band": (280, 4200),
        "move": ["Moving out.", "On my way.", "Course is set.", "Off we go.", "Heading out."],
    },
    "colony": {
        "speakers": [456, 234], "speed": 1.15, "band": (250, 4200),
        "move": ["Under way.", "Course confirmed.", "Easy does it.", "Moving out.", "We are on our way."],
        "colonize": ["A new home.", "Preparing to land.", "Settlers, get ready."],
    },
    "fighter": {
        "speakers": [486, 786, 864], "speed": 1.25, "band": (280, 4200),
        "move": ["Copy that.", "I'm on it.", "Right away.", "Moving fast.", "No problem."],
        "attack": ["Weapons hot.", "Watch this.", "I see them.", "Moving in.", "Here I come."],
    },
    "bomber": {
        "speakers": [642, 804, 516], "speed": 1.2, "band": (260, 4200),
        "move": ["Roger that.", "Changing course.", "On course.", "Moving out.", "Turning now."],
        "attack": ["Bombs ready.", "Target in sight.", "Ready to drop.", "Here we go.", "Bombs away."],
    },
    "destroyer": {
        "speakers": [594, 432, 570], "speed": 1.2, "band": (240, 4400),
        "move": ["Understood.", "Full speed ahead.", "Turning now.", "Consider it done.", "Yes, commander."],
        "attack": ["All guns ready.", "Open fire.", "Closing in.", "Take them down.", "Fire at will."],
    },
    "battleship": {
        "speakers": [132, 564, 714], "speed": 1.12, "band": (200, 4800),
        "move": ["As you command.", "Setting course.", "Engines on.", "At once.", "We are moving."],
        "attack": ["No mercy.", "All guns, fire.", "Battle stations.", "Destroy them.", "They will regret this."],
    },
}


def radio(samples, rate, band, random):
    """Cuts the silence and makes it sound like a radio message."""
    loud = np.flatnonzero(np.abs(samples) > 0.01 * np.abs(samples).max())
    speech = samples[max(loud[0] - int(0.04 * rate), 0):loud[-1] + int(0.04 * rate)]
    speech = speech / np.sqrt(np.mean(speech ** 2))
    band_pass = butter(4, band, "bandpass", fs=rate, output="sos")
    speech = np.tanh(0.45 * sosfilt(band_pass, speech))
    speech = sosfilt(band_pass, speech)
    speech /= np.sqrt(np.mean(speech ** 2))

    # The transmitter is switched on a moment before the speech and off after it.
    before, after = int(0.03 * rate), int(0.05 * rate)
    message = np.concatenate([np.zeros(before), speech, np.zeros(after)])
    hiss = sosfilt(band_pass, random.normal(size=len(message)))
    message += 0.05 * hiss
    for start, seconds in ((0, 0.015), (len(message) - after, 0.04)):
        length = int(seconds * rate)
        message[start:start + length] += 0.9 * hiss[start:start + length] * np.linspace(1.0, 0.0, length)
    fade = int(0.008 * rate)
    message[:fade] *= np.linspace(0.0, 1.0, fade)
    message[-fade:] *= np.linspace(1.0, 0.0, fade)
    message *= 0.16
    return np.clip(message, -0.9, 0.9)


def words(text):
    return re.sub("[^a-z ]", "", text.lower().replace("-", " ").replace("underway", "under way").replace("i'm", "i am").replace("into", "in to")).split()


def understood(recogniser, samples, rate):
    padded = np.concatenate([np.zeros(rate // 3), samples, np.zeros(rate // 2)])
    stream = recogniser.create_stream()
    stream.accept_waveform(16000, resample_poly(padded, 320, rate // 50).astype(np.float32))
    recogniser.decode_stream(stream)
    return stream.result.text.strip()


def main():
    speakers, whisper = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    model = next(speakers.glob("*.onnx"))
    speech = sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(model=sherpa_onnx.OfflineTtsModelConfig(
        vits=sherpa_onnx.OfflineTtsVitsModelConfig(model=str(model), tokens=str(speakers / "tokens.txt"),
                                                   data_dir=str(speakers / "espeak-ng-data"), noise_scale=0.5, noise_scale_w=0.6),
        num_threads=2)))
    recogniser = sherpa_onnx.OfflineRecognizer.from_whisper(
        encoder=str(whisper / "base.en-encoder.int8.onnx"), decoder=str(whisper / "base.en-decoder.int8.onnx"),
        tokens=str(whisper / "base.en-tokens.txt"), num_threads=2)
    random = np.random.default_rng(1)

    unclear = 0
    for ship in sys.argv[3:] or SHIPS:
        voice = SHIPS[ship]
        for number, speaker in enumerate(voice["speakers"], 1):
            folder = OUTPUT / f"{ship}{number}"
            folder.mkdir(parents=True, exist_ok=True)
            for order in ("move", "attack", "colonize"):
                for line, text in enumerate(voice.get(order, []), 1):
                    # The model speaks a little differently each time.
                    for _ in range(ATTEMPTS):
                        audio = speech.generate(text, sid=speaker, speed=voice["speed"])
                        message = radio(np.array(audio.samples), audio.sample_rate, voice["band"], random)
                        heard = understood(recogniser, message, audio.sample_rate)
                        if words(heard) == words(text):
                            break
                    else:
                        unclear += 1
                        print(f"unclear: {ship}{number} {order}{line}: {text!r} sounds like {heard!r}")
                    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "f32le", "-ar", str(audio.sample_rate), "-ac", "1", "-i", "-",
                                    "-map_metadata", "-1", "-c:a", "libvorbis", "-q:a", "4", str(folder / f"{order}{line}.ogg")],
                                   input=message.astype(np.float32).tobytes(), check=True)
    print(f"{unclear} lines are not clear")


if __name__ == "__main__":
    main()
