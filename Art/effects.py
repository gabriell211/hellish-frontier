"""Build the original mono field effects with numpy, no sample libraries."""
from pathlib import Path
import wave

import numpy as np

RATE = 44100
DEST = Path(__file__).resolve().parents[1] / "Content" / "AudioPCM"


class Effect:
    def __init__(self, duration, seed):
        self.samples = np.zeros(round(duration * RATE))
        self.rng = np.random.default_rng(seed)

    def layer(self, start, decay, level, center, width, attack=.00035):
        """Excite a spectral band with white noise, then shape its envelope."""
        i = round(start * RATE)
        n = min(len(self.samples) - i, round((8 * decay + attack) * RATE))
        t = np.arange(n) / RATE
        f = np.fft.rfftfreq(n, d=1 / RATE)
        band = np.exp(-.5 * ((f - center) / width)**2)
        band *= f**2 / (f**2 + 40**2)
        band *= 1 / (1 + (f / 14000)**6)
        signal = np.fft.irfft(np.fft.rfft(self.rng.normal(size=n)) * band, n=n)
        signal /= np.sqrt(np.mean(signal**2))
        envelope = -np.expm1(-t / attack) * np.exp(-t / decay)
        self.samples[i:i+n] += level * signal * envelope

    def save(self, name, gain, peak):
        audio = np.tanh(gain * self.samples)
        # A short end taper keeps the tail clean if a new cue interrupts it.
        audio[-882:] *= np.linspace(1, 0, 882)
        audio *= peak / np.max(np.abs(audio))
        pcm = np.rint(audio * 32767).astype("<i2")
        with wave.open(str(DEST / (name + ".wav")), "wb") as wav:
            wav.setparams((1, 2, RATE, len(pcm), "NONE", "not compressed"))
            wav.writeframes(pcm.tobytes())


def shot():
    s = Effect(.54, 761)
    # Short crack, body and a darker pressure tail.
    s.layer(.000, .007, .65, 4300, 2700, .0001)
    s.layer(.001, .016, .48, 1320, 900)
    s.layer(.001, .027, .38, 330, 205)
    s.layer(.003, .038, .54, 118, 44)
    s.layer(.009, .065, .28, 84, 21, .006)
    s.layer(.027, .013, .14, 2460, 1100)
    # Unequally spaced reflections from facades and the distant hillside.
    for t, level in ((.036, .125), (.061, .085), (.114, .047), (.209, .019)):
        s.layer(t, .026, level, 1300, 1100, .0015)
        s.layer(t, .059, level, 385, 295, .0025)
    s.layer(.086, .107, .048, 570, 340, .023)
    s.save("Shot", 1.62, .91)


def hit():
    s = Effect(.64, 729)
    # Plate impact. The narrow, inharmonic modes decay independently.
    s.layer(.004, .009, .54, 3750, 3200)
    s.layer(.006, .021, .36, 419, 154)
    for freq, width, level, decay in (
        (689, 7.5, .25, .117), (1181, 4.3, .19, .159),
        (2119, 9, .22, .118), (3183, 14, .125, .068),
        (3851, 34, .1, .058), (5597, 37, .09, .047)
    ):
        s.layer(.007, decay, level, freq, width, .0007)
    s.layer(.034, .029, .077, 1860, 740)
    s.save("Hit", 1.25, .68)


def reload():
    s = Effect(1.45, 672)

    def catch(t, level, scale):
        # A textured click with a second contact a few milliseconds later.
        s.layer(t, .012, level * .42, 2100 * scale, 1850)
        s.layer(t+.002, .023, level * .45, 573 * scale, 149)
        s.layer(t+.007, .027, level * .26, 174 * scale, 65)
        s.layer(t+.011, .017, level * .23, 4155 * scale, 1710)
        s.layer(t+.013, .036, level * .12, 2724 * scale, 20)

    def scuff(t, length, level):
        s.layer(t, length, level, 1540, 1110, length * .68)
        s.layer(t, length, level * 1.8, 264, 125, length * .4)

    scuff(0, .117, .16)
    catch(.137, .6, 1.16)
    scuff(.187, .061, .22)
    catch(.251, .73, .83)
    catch(.302, .28, 1.39)
    scuff(.392, .128, .19)
    scuff(.691, .061, .23)
    catch(.796, .35, 1.21)
    catch(.845, 1.04, .94)
    catch(.888, .4, 1.45)
    scuff(.951, .053, .18)
    for i in range(7):
        s.layer(1.061+i*.012, .007, .105, 2390+i*230, 1550)
    catch(1.154, .72, 1.35)
    scuff(1.181, .035, .22)
    catch(1.215, .93, .8)
    catch(1.25, .29, 1.02)
    scuff(1.29, .043, .11)
    s.save("Reload", 1.6, .68)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    shot()
    hit()
    reload()
