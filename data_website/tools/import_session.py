"""
Copies one data_glitchbending session into the website (public/data/).

    python tools/import_session.py <session folder in data_glitchbending/captures> <the pulsoid .csv it replayed>

For each hour 1-12 it writes public/data/hour_XX/:
    model.obj / model.mtl     the glitched model (numbers rounded a little -> smaller download)
    color.jpg / alpha.png     its colors + see-through parts
    screenshot.jpg            the hour's picture for the home screen box
    bpm.json                  the hour's heart rate for the graph
and public/data/hours.json with each hour's summary (avg bpm, model, glitch).
Needs Pillow (pip install pillow).
"""
import csv, json, re, shutil, sys
from datetime import datetime, timedelta
from pathlib import Path
from PIL import Image

session, pulsoid_csv = Path(sys.argv[1]), Path(sys.argv[2])
out_root = Path(__file__).resolve().parent.parent / 'public' / 'data'
if out_root.exists():
    shutil.rmtree(out_root)
out_root.mkdir(parents=True)

# ---- the heart rate readings (seconds since epoch, bpm, local clock) ----
readings = []
with open(pulsoid_csv, newline='') as f:
    for row in csv.DictReader(f):
        local = next(v for k, v in row.items() if k.startswith('date_time_') and not k.endswith('utc'))
        readings.append((int(row['unix_millis']) / 1000, int(row['beats_per_minute']), datetime.fromisoformat(local)))
readings.sort(key=lambda r: r[0])
start_t, start_clock = readings[0][0], readings[0][2]

hours = list(csv.DictReader(open(session / 'hours.csv', newline='')))

def slim_obj(src, dst):
    # 6 significant digits -> 4 decimals for positions, 5 for texture spots (still sub-pixel on a 4096 texture)
    num = re.compile(r'-?\d+\.\d+(?:e-?\d+)?')
    with open(src) as fi, open(dst, 'w', newline='\n') as fo:
        for line in fi:
            if line.startswith('mtllib'):
                fo.write('mtllib model.mtl\n')
            elif line.startswith('v '):
                fo.write('v ' + ' '.join(f'{float(x):.4f}'.rstrip('0').rstrip('.') for x in line.split()[1:]) + '\n')
            elif line.startswith('vt '):
                fo.write('vt ' + ' '.join(f'{float(x):.5f}'.rstrip('0').rstrip('.') for x in line.split()[1:]) + '\n')
            else:
                fo.write(line)

summary = []
for h in hours:
    n = int(h['hour'])
    name = f'hour_{n:02d}'
    out = out_root / name
    out.mkdir()
    slim_obj(session / f'{name}_model.obj', out / 'model.obj')
    mtl = (session / f'{name}_model.mtl').read_text()
    mtl = mtl.replace(f'{name}_model_color.jpg', 'color.jpg').replace(f'{name}_model_alpha.png', 'alpha.png')
    (out / 'model.mtl').write_text(mtl)
    Image.open(session / f'{name}_model_color.jpg').convert('RGB').save(out / 'color.jpg', quality=85, optimize=True)
    has_alpha = (session / f'{name}_model_alpha.png').exists()
    if has_alpha:
        shutil.copy(session / f'{name}_model_alpha.png', out / 'alpha.png')
    shutil.copy(session / f'{name}_screenshot.jpg', out / 'screenshot.jpg')

    t0 = start_t + (n - 1) * 3600
    hour_readings = [[round(t - t0, 1), b] for t, b, _ in readings if t0 <= t < t0 + 3600]
    clock = (start_clock + timedelta(hours=n - 1)).strftime('%H:%M:%S')
    json.dump({'hour': n, 'start_clock': clock, 'length_seconds': 3600, 'readings': hour_readings},
              open(out / 'bpm.json', 'w'), separators=(',', ':'))
    summary.append({'hour': n, 'start_clock': clock, 'avg_bpm': float(h['avg_bpm'] or 0),
                    'model': int(h['model']), 'glitch': h['glitch_after'], 'alpha': has_alpha})
    print(f'{name}: {len(hour_readings)} readings, model {h["model"]}, glitch {h["glitch_after"]}')

json.dump(summary, open(out_root / 'hours.json', 'w'), indent=1)
size = sum(p.stat().st_size for p in out_root.rglob('*') if p.is_file())
print(f'done -> {out_root} ({size / 1e6:.0f} MB)')
