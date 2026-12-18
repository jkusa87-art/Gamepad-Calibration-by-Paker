#!/usr/bin/env python3
"""Grafika programu z jednego źródła (klatki w art/klatki): animacja ikony oraz obrazy instalatora.
Wymaga tylko Pillow. Użycie: python art/make_art.py"""
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
BG, ORANGE = (247, 245, 242), (240, 138, 36)


def keyframes():
    d = os.path.join(ROOT, 'art', 'klatki')
    names = sorted(n for n in os.listdir(d) if n.startswith('klatka-') and n.endswith('.png'))
    return [Image.open(os.path.join(d, n)).convert('RGBA').resize((512, 512), Image.LANCZOS) for n in names]


def anim_sequence(keys, size=256, hold=320, hold_last=1100, steps=3, step_ms=55):
    """Klatki kluczowe z płynnymi przejściami; na ostatniej (gotowe) dłuższe zatrzymanie, potem od nowa."""
    ks = [k.resize((size, size), Image.LANCZOS) for k in keys]
    seq, dur = [], []
    for i, a in enumerate(ks):
        seq.append(a)
        dur.append(hold_last if i == len(ks) - 1 else hold)
        b = ks[(i + 1) % len(ks)]
        for s in range(1, steps + 1):
            seq.append(Image.blend(a, b, s / (steps + 1)))
            dur.append(step_ms)
    return seq, dur


def welcome(frame):
    im = Image.new('RGB', (328, 628), BG)
    im.paste(ORANGE, (0, 0, 328, 16))
    f = frame.resize((280, 280), Image.LANCZOS)
    im.paste(f, (24, 130), f)
    return im


def header(frame):
    im = Image.new('RGB', (300, 114), BG)
    im.paste(ORANGE, (0, 104, 300, 114))
    f = frame.resize((100, 100), Image.LANCZOS)
    im.paste(f, (196, 2), f)
    return im


def main():
    keys = keyframes()
    seq, dur = anim_sequence(keys)
    for d in ('assets', os.path.join('desktop', 'assets')):
        out = os.path.join(ROOT, d)
        os.makedirs(out, exist_ok=True)
        seq[0].save(os.path.join(out, 'icon-anim.webp'), save_all=True, append_images=seq[1:], duration=dur,
                    loop=0, lossless=False, quality=86, method=6)
    inst = os.path.join(ROOT, 'desktop')
    welcome(keys[0]).save(os.path.join(inst, 'welcome.bmp'))
    for i, f in enumerate([keys[0], keys[2], keys[3], keys[-1]], 1):
        welcome(f).save(os.path.join(inst, 'welcome-%d.bmp' % i))
    header(keys[0]).save(os.path.join(inst, 'header.bmp'))
    print('Art done.')


if __name__ == '__main__':
    main()
