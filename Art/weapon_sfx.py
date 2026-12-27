"""The three Serra training cues. Synthesize from scratch with NumPy/SciPy.

Run python Art/weapon_sfx.py to rebuild. The audio bridge expects the same
44-byte header and 44.1 kHz mono PCM16 as the instructor and the legacy Shot.
"""
from pathlib import Path
import wave

import numpy as np
from scipy import signal

FS = 48000
OUTPUT_RATE = 44100
DEST = Path(__file__).resolve().parents[1] / 'Content' / 'AudioPCM'


def samples(ms):
    return round(ms * FS / 1000)


def band(x, low, high):
    return signal.sosfilt(signal.butter(2, [low, high], 'bandpass', fs=FS, output='sos'), x)


def rms(x):
    return np.sqrt(np.mean(x*x))


class Sound:
    """A transient, a bank of struck resonances, and a finite outdoor echo."""

    def __init__(self, ms, seed):
        self.rng = np.random.default_rng(seed)
        self.track = np.zeros(samples(ms))

    def add(self, ms, x):
        at = samples(ms)
        part = self.track[at:at+len(x)]
        part += x[:len(part)]

    def air(self, ms, gain, low, high, decay, attack=.18):
        # Pre-roll filtered noise so even a very short hit has bass from onset.
        n = samples(decay*9 + attack)
        noise = band(self.rng.standard_normal(n + samples(60)), low, high)[-n:]
        t = np.arange(n)*1000/FS
        x = noise * (-np.expm1(-t/attack)) * np.exp(-t/decay)
        self.add(ms, x * (gain / rms(noise)))

    def knock(self, ms, gain, freq, decay, bend=.08):
        # Brief, inharmonic modes. The pitch settles rapidly after the strike.
        t = np.arange(samples(9*decay))/FS
        k = 4200/decay
        phase = 2*np.pi*freq*(t - bend*np.expm1(-k*t)/k)
        self.add(ms, gain*np.sin(phase)*np.exp(-t*1000/decay))

    def pulse(self, ms, gain, width):
        # Near-field pressure front followed by rarefaction, zero-area.
        t = np.arange(samples(13*width))*1000/(FS*width)
        self.add(ms, gain*(1-t)*np.exp(-t))

    def contact(self, ms, gain, size):
        # A pair of hard contacts excite the same chassis, at different points.
        self.air(ms, gain*.8, 1600/size, 9300/size, 1.2*size, .055)
        self.air(ms+.65, gain*.45, 400/size, 1470/size, 3.9*size)
        for hz, ratio, decay in ((527,.46,4), (1540,.38,6), (3477,.19,10), (5940,.10,7)):
            self.knock(ms, gain*ratio, hz/size, decay*size, .012)
        self.air(ms+3.2*size, gain*.31, 2160/size, 7300/size, 2.7, .1)

    def outside(self, taps, onset, decay, gain):
        # Reflections of the actual pressure transient, darker with distance.
        # A diffuse hillside return follows the individual facade reflections.
        direct = self.track[:samples(110)].copy()
        direct[-samples(25):] *= np.linspace(1, 0, samples(25))
        for delay, amount, cutoff in taps:
            bounce = band(direct, 144, cutoff)
            self.add(delay, amount*bounce)
        t = np.arange(samples(decay*8))*1000/FS
        scatter = self.rng.normal(size=len(t)) * np.exp(-t/decay)*(-np.expm1(-t/8))
        scatter /= np.linalg.norm(scatter)
        response = signal.fftconvolve(scatter, band(direct, 105, 2250))
        self.add(onset, response*gain)

    def finish(self):
        filtered = band(self.track, 34, 14900)
        # A soft knee on the loudest impulses leaves the reflections intact.
        x = np.tanh(filtered*1.24)
        # Asymmetric impulses can shift the baseline after saturation.
        x = signal.sosfilt(signal.butter(1, 18, 'highpass', fs=FS, output='sos'), x)
        x = signal.resample_poly(x, OUTPUT_RATE//300, FS//300)
        x[:5] *= np.linspace(0, 1, 5)
        x[-2205:] *= np.cos(np.linspace(0, np.pi/2, 2205))**2
        x[-110:] = 0
        # Check the reconstructed waveform too, not just integer sample peaks.
        peak = np.max(np.abs(signal.resample_poly(x, 4, 1)))
        return .86*x/peak


def hf07():
    s = Sound(585, 67207)
    # Split snap, broad midrange bark, and two low pressure lobes.
    s.pulse(.14, 1.12, .49)
    s.air(.12, .64, 2540, 12100, 5.6, .05)
    s.air(.6, .52, 650, 3480, 16)
    s.pulse(3.77, -.69, .27)
    s.air(3.68, .44, 1510, 7630, 5.9, .08)
    s.air(2.1, .45, 185, 950, 23, .52)
    s.knock(.47, .85, 98, 23, .88)
    s.air(3, .33, 71, 212, 37, 1.6)
    s.air(10, .18, 55, 113, 47, 2.8)
    s.outside([(16,.18,6800), (37,-.14,4520), (73,.094,2970),
               (147,.086,2150), (217,-.041,1830)], 29, 103, .34)
    s.air(41, .086, 188, 1430, 65, 7)
    s.contact(20, .21, 1.17)
    s.air(37, .065, 1320, 5080, 11, 4)
    s.contact(61, .125, .98)
    return s.finish()


def hf09():
    s = Sound(320, 91609)
    # Compact, much brighter pop. Leave a clean gap before the next round.
    s.pulse(.14, .78, .23)
    s.air(.11, .68, 3760, 13600, 2.9, .05)
    s.air(.47, .54, 1120, 4750, 7.8, .08)
    s.air(1.7, .35, 397, 1680, 11)
    s.knock(.71, .82, 155, 14, .42)
    s.air(2, .38, 112, 288, 22, .91)
    s.air(1, .22, 83, 180, 21, .6)
    s.outside([(9,-.19,7600), (24,.14,5620), (47,-.084,3510),
               (102,.046,2380)], 18, 57, .26)
    s.air(8, .19, 710, 5340, 13, 1.1)
    s.contact(13.7, .26, .84)
    s.air(19, .052, 1380, 4700, 6, 2)
    s.contact(34, .135, .77)
    return s.finish()


def hf12():
    s = Sound(945, 21312)
    # Wide low-frequency crest under a sharp crack. Longer open-air return.
    s.pulse(.13, 1.28, .61)
    s.air(.11, .59, 2430, 12500, 5.9, .041)
    s.air(.55, .5, 680, 3270, 18)
    s.air(2.7, .54, 160, 841, 33, .41)
    s.knock(.66, .85, 68, 36, 1.2)
    s.air(5, .48, 51, 141, 58, 2)
    s.air(7, .2, 44, 112, 76, 5)
    s.pulse(8.7, -.75, .39)
    s.air(8.6, .33, 1640, 8610, 5.8, .06)
    s.outside([(23,.16,6810), (53,-.14,4430), (101,.096,3130),
               (191,.12,2790), (341,-.057,1830), (489,.033,1510)], 47, 152, .32)
    s.air(59, .079, 76, 330, 99, 19)
    s.contact(37, .18, 1.35)
    s.air(121, .075, 510, 3860, 17, 5.8)
    s.contact(152, .19, 1.18)
    s.contact(208, .11, 1.44)
    return s.finish()


def write(name, signal_in, interval, count, gain):
    data = np.rint(signal_in*32767).astype('<i2')
    assert data[0] == data[-1] == 0
    # Verify the whole magazine at the minimum in-game cooldown.
    step = round(OUTPUT_RATE*interval)
    burst = np.zeros(len(data)+(count-1)*step)
    for i in range(count):
        burst[i*step:i*step+len(data)] += data.astype(float)*gain/32768
    peak = np.max(np.abs(signal.resample_poly(burst, 4, 1)))
    assert peak < .92
    print(f'{name}  {len(data)/OUTPUT_RATE:.3f}s  burst peak {20*np.log10(peak):.1f} dBTP')
    with wave.open(str(DEST / (name+'.wav')), 'wb') as f:
        f.setparams((1, 2, OUTPUT_RATE, len(data), 'NONE', 'not compressed'))
        f.writeframes(data.tobytes())


if __name__ == '__main__':
    DEST.mkdir(parents=True, exist_ok=True)
    write('Shot07', hf07(), .140, 12, .53)
    write('Shot09', hf09(), .081, 24, .44)
    write('Shot12', hf12(), .460, 6, .62)
