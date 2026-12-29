#!/usr/bin/env python3
"""Sintetiza los efectos y la música del juego. Requiere numpy y ffmpeg."""
import subprocess
import tempfile
import wave
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent / "assets"
RATE = 44100
rng = np.random.default_rng(7)


def seconds(length):
    return np.arange(int(RATE * length)) / RATE


def noise_band(count, low, high, slope=0.0):
    """Ruido limitado en frecuencia. Es periódico: se repite sin cortes."""
    freq = np.fft.rfftfreq(count, 1 / RATE)
    gain = np.where((freq >= low) & (freq <= high), 1.0, 0.0)
    gain[1:] *= (freq[1:] / max(low, 1.0)) ** slope
    phase = rng.uniform(0, 2 * np.pi, len(freq))
    signal = np.fft.irfft(gain * np.exp(1j * phase), count)
    return signal / np.max(np.abs(signal))


def write_wav(path, signal, peak):
    data = np.atleast_2d(signal.T).T
    data = data / np.max(np.abs(data)) * peak
    with wave.open(str(path), "wb") as out:
        out.setnchannels(data.shape[1])
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes((data * 32767).astype("<i2").tobytes())


def write_ogg(path, signal, peak):
    with tempfile.TemporaryDirectory() as folder:
        raw = Path(folder) / "raw.wav"
        write_wav(raw, signal, peak)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", raw, "-c:a", "libvorbis", "-q:a", "4", path], check=True)


def engine():
    # Todas las frecuencias son múltiplos de 0.5 Hz: el ciclo de 2 s cierra exacto.
    t = seconds(2.0)
    hum = sum(np.sin(2 * np.pi * 55 * k * t + k) / k ** 1.3 for k in range(1, 9))
    hum += 0.6 * np.sin(2 * np.pi * 55.5 * t) + 0.4 * np.sin(2 * np.pi * 82.5 * t)
    air = noise_band(len(t), 60, 1400, -0.7)
    return hum * 0.35 * (1 + 0.12 * np.sin(2 * np.pi * 6 * t)) + air * 0.9


def shot():
    t = seconds(0.26)
    freq = 220 + 1500 * np.exp(-t * 17)
    tone = np.sin(2 * np.pi * np.cumsum(freq) / RATE)
    tone += 0.35 * np.sign(np.sin(np.pi * np.cumsum(freq) / RATE))
    return tone * np.exp(-t * 15) * np.minimum(t * 900, 1)


def explosion():
    t = seconds(1.9)
    boom = np.sin(2 * np.pi * np.cumsum(28 + 70 * np.exp(-t * 7)) / RATE) * np.exp(-t * 3.2)
    rumble = noise_band(len(t), 30, 600, -0.6) * np.exp(-t * 2.6)
    crack = noise_band(len(t), 600, 7000, -0.4) * np.exp(-t * 15)
    return (boom + 1.5 * rumble + 0.8 * crack) * np.minimum(t * 500, 1)


def crash():
    t = seconds(0.8)
    metal = sum(np.sin(2 * np.pi * f * t) * np.exp(-t * d) for f, d in ((143, 7), (311, 10), (487, 13), (791, 18), (1277, 24)))
    return (0.5 * metal + 1.3 * noise_band(len(t), 60, 2500, -0.5) * np.exp(-t * 13)) * np.minimum(t * 900, 1)


def travel():
    # El destello del salto cae a los 1.5 s.
    t = seconds(3.4)
    rise = np.clip(t / 1.5, 0, 1) ** 2
    sweep = np.sin(2 * np.pi * np.cumsum(50 + 500 * np.where(t < 1.5, rise, np.exp(-(t - 1.5) * 2.4))) / RATE)
    envelope = np.where(t < 1.5, rise, np.exp(-(t - 1.5) * 2.0))
    after = np.maximum(t - 1.5, 0)
    boom = np.sin(2 * np.pi * np.cumsum(30 + 45 * np.exp(-after * 5)) / RATE) * np.exp(-after * 2.6) * (t >= 1.5)
    wind = noise_band(len(t), 150, 5000, -0.5)
    return 0.3 * sweep * envelope + 1.1 * wind * envelope + 0.9 * boom


def portal():
    t = seconds(1.5)
    bell = sum(np.sin(2 * np.pi * f * t * (1 + 0.02 * np.sin(5 * t))) for f in (196, 294, 392, 588))
    return (0.25 * bell + 0.7 * noise_band(len(t), 200, 3000, -0.5)) * np.sin(np.pi * t / t[-1]) ** 2


def click():
    t = seconds(0.07)
    return np.sin(2 * np.pi * 950 * t) * np.exp(-t * 70) * np.minimum(t * 1500, 1)


def music():
    """Cuatro acordes largos con coro; el final se funde con el inicio."""
    bar = 16.0
    total = int(RATE * bar * 4)
    left, right = np.zeros(total), np.zeros(total)
    chords = [(55.0, 110.0, 164.81, 246.94, 329.63), (43.65, 130.81, 174.61, 220.0, 329.63),
              (49.0, 98.0, 146.83, 246.94, 293.66), (41.2, 123.47, 164.81, 196.0, 369.99)]
    t = seconds(bar + 6.0)
    envelope = np.clip(t / 6.0, 0, 1) * np.clip((bar + 6.0 - t) / 6.0, 0, 1)
    envelope = np.sin(envelope * np.pi / 2) ** 2
    for index, chord in enumerate(chords):
        where = (np.arange(len(t)) + int(index * bar * RATE)) % total
        for note in chord:
            for side, buffer in ((-1, left), (1, right)):
                voice = np.zeros(len(t))
                for detune in (0.9975, 1.0, 1.0025):
                    phase = rng.uniform(0, 2 * np.pi)
                    f = note * detune * (1 + side * 0.0007)
                    voice += np.sin(2 * np.pi * f * t + phase) + 0.28 * np.sin(4 * np.pi * f * t) + 0.1 * np.sin(6 * np.pi * f * t)
                swell = 1 + 0.35 * np.sin(2 * np.pi * t * rng.uniform(0.04, 0.11) + rng.uniform(0, 6))
                np.add.at(buffer, where, voice * envelope * swell * (60 / note) ** 0.45)
    # Notas sueltas y lejanas, con eco.
    scale = (440.0, 493.88, 587.33, 659.26, 880.0)
    for start in np.arange(3.0, bar * 4, 5.3):
        t = seconds(5.0)
        tone = np.sin(2 * np.pi * rng.choice(scale) * t) * np.exp(-t * 1.5) * np.minimum(t * 30, 1)
        for echo in range(4):
            where = (np.arange(len(t)) + int((start + echo * 0.62) * RATE)) % total
            pan = 0.5 + 0.4 * np.sin(start + echo * 2.0)
            np.add.at(left, where, tone * 0.9 * 0.55 ** echo * (1 - pan))
            np.add.at(right, where, tone * 0.9 * 0.55 ** echo * pan)
    hush = noise_band(total, 80, 900, -0.9)
    return np.stack([left + hush * 0.8, right + np.roll(hush, 9000) * 0.8], axis=1)


(ROOT / "sounds").mkdir(parents=True, exist_ok=True)
(ROOT / "music").mkdir(parents=True, exist_ok=True)
for name, make, peak in (("motor", engine, 0.7), ("disparo", shot, 0.5), ("explosion", explosion, 0.9),
                         ("choque", crash, 0.8), ("viaje", travel, 0.8), ("portal", portal, 0.7), ("clic", click, 0.4)):
    write_wav(ROOT / "sounds" / f"{name}.wav", make(), peak)
write_ogg(ROOT / "music" / "ambiente.ogg", music(), 0.7)
print("Sonidos generados en", ROOT)
