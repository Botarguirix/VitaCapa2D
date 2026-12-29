"""Pasa una carpeta de música (.ogg, .wav, .mp3, .flac) a AAC-LC de 44,1 kHz estéreo (ADTS), que la Vita descodifica por hardware.
Uso: python musica_a_aac.py <carpeta_entrada> <carpeta_salida> [ffmpeg]     Convierte solo música que tengas derecho a usar."""
import os, shutil, subprocess, sys
if len(sys.argv) < 3: sys.exit(__doc__)
ent, sal = sys.argv[1:3]
ff = sys.argv[3] if len(sys.argv) > 3 else shutil.which('ffmpeg')
if not ff: sys.exit('Falta ffmpeg: ponlo en el PATH o pasa su ruta como tercer dato.')
n = 0
for raiz, _, fs in os.walk(ent):
    for f in sorted(fs):
        if not f.lower().endswith(('.ogg', '.wav', '.mp3', '.flac')): continue
        o = os.path.join(raiz, f); d = os.path.join(sal, os.path.relpath(os.path.splitext(o)[0], ent) + '.aac')
        os.makedirs(os.path.dirname(d), exist_ok=True)
        subprocess.run([ff, '-v', 'error', '-y', '-i', o, '-vn', '-ac', '2', '-ar', '44100', '-c:a', 'aac', '-profile:a', 'aac_low', '-b:a', '128k', '-f', 'adts', d], check=True)
        print(f'{o} -> {d} ({os.path.getsize(d) // 1024} KB)'); n += 1
print(f'{n} temas')
