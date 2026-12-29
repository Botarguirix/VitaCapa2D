"""Convierte en GIF una grabación de gfx::record (RGB565, 480x272). Uso: python raw_a_gif.py salida.gif <ms por fotograma> grabacion.raw"""
import sys
import numpy as np
from PIL import Image
if len(sys.argv) != 4: sys.exit(__doc__)
im = [Image.fromarray(np.stack([(q >> 11) * 255 // 31, ((q >> 5) & 63) * 255 // 63, (q & 31) * 255 // 31], -1).astype('uint8'))
      for q in np.fromfile(sys.argv[3], '<u2').reshape(-1, 272, 480).astype(np.int32)]
m = Image.new('RGB', (480, 272 * 6))
for k in range(6): m.paste(im[k * (len(im) - 1) // 5], (0, 272 * k))
pal = m.quantize(255); o = [i.quantize(palette=pal, dither=0) for i in im]
o[0].save(sys.argv[1], save_all=True, append_images=o[1:], duration=int(sys.argv[2]), loop=0, optimize=True)
print(len(o), 'fotogramas')
