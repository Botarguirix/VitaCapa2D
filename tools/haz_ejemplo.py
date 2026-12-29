"""Genera el material del ejemplo (dibujos, efecto y melodía), hecho por este programa. Uso: python haz_ejemplo.py [ffmpeg.exe]
Sin ffmpeg no rehace la música. Necesita Pillow y numpy. La fuente (Press Start 2P, OFL) viene aparte."""
import os, subprocess, sys, tempfile, wave
import numpy as np
from PIL import Image, ImageDraw, ImageFont
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ejemplo')
D, S = os.path.join(R, 'datos'), os.path.join(R, 'sce_sys')
L = os.path.join(S, 'livearea', 'contents')
os.makedirs(D, exist_ok=True); os.makedirs(L, exist_ok=True)

b = Image.new('RGBA', (16, 16)); d = ImageDraw.Draw(b)
d.ellipse((1, 1, 14, 14), fill=(200, 200, 200, 255), outline=(90, 90, 90, 255)); d.rectangle((4, 4, 6, 6), fill=(255, 255, 255, 255))
b.save(os.path.join(D, 'bola.png'))

def imagen(w, h, texto, tam, fichero):
    im = Image.new('RGB', (w, h), (18, 20, 32)); d = ImageDraw.Draw(im); rng = np.random.default_rng(3)
    for _ in range(w * h // 2500):
        x, y, r = rng.integers(0, w), rng.integers(0, h), int(rng.integers(3, 12))
        d.ellipse((x - r, y - r, x + r, y + r), fill=tuple(int(v) for v in rng.integers(45, 120, 3)))
    f = ImageFont.truetype(os.path.join(D, 'fuente.ttf'), tam); q = d.multiline_textbbox((0, 0), texto, font=f, align='center')
    d.multiline_text(((w - q[2]) / 2, (h - q[3]) / 2), texto, font=f, align='center', fill=(255, 255, 255), stroke_width=2, stroke_fill=(0, 0, 0))
    im.quantize(128).save(fichero)     # la Vita pide PNG de 8 bits con paleta
imagen(128, 128, 'Vita\nCapa\n2D', 20, os.path.join(S, 'icon0.png'))
imagen(840, 500, 'VitaCapa2D', 48, os.path.join(L, 'bg.png'))
imagen(280, 158, 'EJEMPLO', 24, os.path.join(L, 'startup.png'))

def wav(ruta, x, sr, ch):
    with wave.open(ruta, 'wb') as w:
        w.setnchannels(ch); w.setsampwidth(2); w.setframerate(sr); w.writeframes((np.clip(x, -1, 1) * 32000).astype('<i2').tobytes())
t = np.arange(int(48000 * .16)) / 48000
wav(os.path.join(D, 'bip.wav'), np.sin(2 * np.pi * (500 * t + 2200 * t * t)) * np.exp(-t * 18) * .8, 48000, 1)

if len(sys.argv) > 1:
    sr, paso = 44100, .2
    acordes = [(57, 60, 64), (53, 57, 60), (48, 52, 55), (55, 59, 62)]     # la menor, fa, do, sol
    n = int(sr * paso); x = np.zeros(n * 64)
    hz = lambda m: 440 * 2 ** ((m - 69) / 12)
    for i in range(64):
        a = acordes[i // 16 % 4]; q = np.arange(n) / sr
        nota = a[(0, 1, 2, 1)[i % 4]] + (12 if i % 8 > 3 else 0)
        x[i * n:(i + 1) * n] += .3 * np.sign(np.sin(2 * np.pi * hz(nota) * q)) * np.exp(-q * 9) + .35 * np.sin(2 * np.pi * hz(a[0] - 24) * q) * np.minimum(1, (paso - q) * 60)
    with tempfile.TemporaryDirectory() as tmp:
        w = os.path.join(tmp, 'm.wav'); wav(w, np.repeat(x[:, None], 2, 1), sr, 2)
        for args, ext in ((['-c:a', 'libvorbis', '-q:a', '3'], 'ogg'), (['-c:a', 'aac', '-profile:a', 'aac_low', '-b:a', '128k', '-f', 'adts'], 'aac')):
            subprocess.run([sys.argv[1], '-v', 'error', '-y', '-i', w, *args, os.path.join(D, 'musica.' + ext)], check=True)
print('ejemplo listo')
