from array import array
from pathlib import Path
import math
import random
import sys
import wave


SAMPLE_RATE = 22050
OUTPUT = Path(__file__).resolve().parents[1] / "assets" / "audio"


def write_audio(name, samples, peak=0.75):
    maximum = max((abs(sample) for sample in samples), default=1) or 1
    pcm = array("h", (int(max(-1, min(1, sample / maximum * peak)) * 32767) for sample in samples))
    if sys.byteorder == "big":
        pcm.byteswap()
    with wave.open(str(OUTPUT / f"{name}.wav"), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(SAMPLE_RATE)
        output.writeframes(pcm.tobytes())


def pluck(frequency, duration, seed):
    randomizer = random.Random(seed)
    period = max(2, int(SAMPLE_RATE / frequency))
    delay = [randomizer.uniform(-1, 1) for _ in range(period)]
    result = []
    for index in range(int(duration * SAMPLE_RATE)):
        position = index % period
        sample = delay[position]
        delay[position] = 0.495 * (sample + delay[(position + 1) % period])
        envelope = min(1, index / 90) * min(1, (duration * SAMPLE_RATE - index) / 500)
        result.append(sample * envelope)
    return result


def tone_sequence(name, notes, spacing=0.16, decay=0.8):
    total = [0.0] * int((len(notes) * spacing + decay) * SAMPLE_RATE)
    for index, note in enumerate(notes):
        samples = pluck(note, decay, index + 45)
        offset = int(index * spacing * SAMPLE_RATE)
        for position, sample in enumerate(samples):
            total[offset + position] += sample
    write_audio(name, total, 0.55)


def impact(name, frequency, duration, noise_weight, seed):
    randomizer = random.Random(seed)
    samples = []
    filtered = 0.0
    for index in range(int(duration * SAMPLE_RATE)):
        moment = index / SAMPLE_RATE
        filtered = 0.92 * filtered + 0.08 * randomizer.uniform(-1, 1)
        envelope = min(1, moment / 0.003) * math.exp(-moment * 8 / duration)
        sample = (math.sin(math.tau * frequency * moment) + 0.35 * math.sin(math.tau * frequency * 2.7 * moment))
        samples.append((sample * (1 - noise_weight) + filtered * noise_weight * 5) * envelope)
    write_audio(name, samples)


def ambient():
    duration = 24
    samples = [0.0] * (duration * SAMPLE_RATE)
    melody = [293.66, 349.23, 440, 523.25, 440, 349.23, 293.66, 261.63,
              293.66, 349.23, 523.25, 587.33, 523.25, 440, 349.23, 261.63]
    for index, frequency in enumerate(melody):
        offset = int(index * 1.5 * SAMPLE_RATE)
        for position, sample in enumerate(pluck(frequency, 3.5, index + 300)):
            samples[(offset + position) % len(samples)] += sample * 0.42
            samples[(offset + position + 6615) % len(samples)] += sample * 0.12
    for index in range(len(samples)):
        moment = index / SAMPLE_RATE
        swell = 0.7 + 0.3 * math.cos(math.tau * moment / duration)
        samples[index] += swell * (0.028 * math.sin(math.tau * 110 * moment) + 0.018 * math.sin(math.tau * 165 * moment))
    write_audio("ambient", samples, 0.48)


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    impact("select", 740, 0.11, 0.3, 1)
    impact("move", 260, 0.22, 0.5, 2)
    impact("capture", 150, 0.45, 0.6, 3)
    impact("thunder", 45, 1.3, 0.94, 4)
    tone_sequence("menu", [587.33], decay=0.25)
    tone_sequence("invalid", [220, 207.65], spacing=0.08, decay=0.25)
    tone_sequence("check", [440, 587.33, 440], spacing=0.12)
    tone_sequence("win", [293.66, 349.23, 440, 587.33], spacing=0.22, decay=1.3)
    tone_sequence("lose", [349.23, 293.66, 220], spacing=0.25, decay=1.2)
    ambient()
    print("Generated 9 original sound effects and a 24-second looping soundtrack.")


if __name__ == "__main__":
    main()
