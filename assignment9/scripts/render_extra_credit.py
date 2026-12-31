"""Render the assignment's extra-credit examples and losslessly convert TGA to PNG."""
import argparse
from pathlib import Path
import subprocess

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, default=ROOT / 'x64/Release/particle_system.exe')
    args = parser.parse_args()
    executable = args.exe.resolve()
    png_dir = ROOT / 'outputs/png'
    png_dir.mkdir(parents=True, exist_ok=True)
    cases = [
        ('06a', '06_circle_rungekutta', .1, .1, 100, ['-integrator_color', '-draw_vectors', '.02']),
        ('06b', '06_circle_rungekutta', .05, .05, 200, ['-integrator_color', '-motion_blur']),
        ('06c', '06_circle_rungekutta', .01, .01, 1000, ['-integrator_color', '-motion_blur']),
        ('07a', '07_wave', .01, .2, 100, ['-integrator_color', '-motion_blur']),
        ('07b', '07_wave', .01, .05, 400, ['-integrator_color', '-motion_blur']),
        ('07c', '07_wave', .01, .01, 2000, ['-integrator_color', '-motion_blur']),
        ('09a', '09_wind', .05, .05, 40, ['-motion_blur']),
        ('09b', '09_wind', .05, .05, 80, ['-motion_blur']),
        ('09c', '09_wind', .05, .05, 120, ['-motion_blur']),
    ]
    for suffix, scene, refresh, dt, steps, options in cases:
        tga = ROOT / f'outputs/output9_{suffix}.tga'
        command = [str(executable), '-input', f'inputs/system9_{scene}.txt',
                   '-refresh', str(refresh), '-dt', str(dt), *options,
                   '-steps', str(steps), '-output', str(tga)]
        subprocess.run(command, cwd=ROOT, check=True, timeout=60)
        png = png_dir / f'{tga.stem}.png'
        with Image.open(tga) as source:
            rgb = source.convert('RGB')
            if rgb.size != (250, 250) or rgb.getbbox() is None:
                raise RuntimeError(f'Unexpected or empty render: {tga}')
            rgb.save(png)
            with Image.open(png) as converted:
                if converted.convert('RGB').tobytes() != rgb.tobytes():
                    raise RuntimeError(f'Pixel mismatch: {png}')
        print(f'Validated {png.relative_to(ROOT)} (t={steps * dt:g}s)', flush=True)


if __name__ == '__main__':
    main()
