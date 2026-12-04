#!/usr/bin/env python3
"""
Genera assets/menu-tiles/controls-sel.png y assets/menu-tiles/controls-unsel.png
reconstruyendo la tabla de madera original (160x80) de assets/menu-tiles/
y rotulando "CONTROLES" con la tipografia pixelated.ttf y la paleta del juego.
"""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont


ROOT = Path(__file__).resolve().parent
MENU_TILES_DIR = ROOT / "assets" / "menu-tiles"
FONT_PATH = ROOT / "assets" / "font" / "pixelated.ttf"


def extract_clean_wood_plank() -> Image.Image:
    """Reconstruye el fondo de madera 160x80 combinando los pixeles de madera
    (no verdes) de los botones *_unsel.png existentes."""
    sources = [
        Image.open(MENU_TILES_DIR / name).convert("RGBA")
        for name in ("play-unsel.png", "records-unsel.png", "exit-unsel.png", "back-unsel.png")
    ]
    width, height = sources[0].size
    pixels = [img.load() for img in sources]

    plank = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    out = plank.load()

    # Primera pasada: elegir el pixel menos verde (madera pura) entre las 4 fuentes
    wood_mask = [[False] * width for _ in range(height)]
    for y in range(height):
        for x in range(width):
            best = None
            best_score = 10**9
            for src in pixels:
                r, g, b, a = src[x, y]
                # En madera marron: r > g > b; en letras verdes: g >= r
                greenness = g - r
                if a == 0:
                    if best is None:
                        best = (0, 0, 0, 0)
                    continue
                if greenness < best_score:
                    best_score = greenness
                    best = (r, g, b, a)
            if best is None:
                out[x, y] = (0, 0, 0, 0)
            else:
                out[x, y] = best
                r, g, b, a = best
                if a > 20 and (g - r) < -6:
                    wood_mask[y][x] = True

    # Segunda pasada: rellenar cualquier pixel residual que estuvo cubierto por texto en todas
    # las fuentes interpolando horizontalmente con la veta de madera vecina
    for y in range(height):
        for x in range(width):
            r, g, b, a = out[x, y]
            if a > 20 and not wood_mask[y][x]:
                samples = []
                for dx in range(-18, 19):
                    nx = x + dx
                    if 0 <= nx < width and wood_mask[y][nx]:
                        samples.append((abs(dx), out[nx, y]))
                if samples:
                    samples.sort(key=lambda item: item[0])
                    nearest = [c for _, c in samples[:6]]
                    avg = tuple(sum(c[ch] for c in nearest) // len(nearest) for ch in range(3))
                    out[x, y] = (avg[0], avg[1], avg[2], a)

    return plank


def render_controls_button(plank: Image.Image, selected: bool) -> Image.Image:
    width, height = plank.size
    canvas = plank.copy()

    # Tono ligeramente mas brillante/calido cuando esta seleccionado
    if selected:
        px = canvas.load()
        for y in range(height):
            for x in range(width):
                r, g, b, a = px[x, y]
                if a > 0:
                    px[x, y] = (min(255, int(r * 1.07)), min(255, int(g * 1.06)), min(255, int(b * 1.02)), a)
    else:
        px = canvas.load()
        for y in range(height):
            for x in range(width):
                r, g, b, a = px[x, y]
                if a > 0:
                    px[x, y] = (int(r * 0.94), int(g * 0.94), int(b * 0.94), a)

    # Mascara nitida (sin antialiasing) del texto "CONTROLES" con pixelated.ttf
    font = ImageFont.truetype(str(FONT_PATH), 22)
    text = "CONTROLES"

    mask = Image.new("L", (width, height), 0)
    mdraw = ImageDraw.Draw(mask)
    mdraw.fontmode = "1"  # pixelado nitido sin suavizado

    bbox = mdraw.textbbox((0, 0), text, font=font)
    text_w = bbox[2] - bbox[0]
    text_h = bbox[3] - bbox[1]

    # Centro visual real de la tabla de madera (desplazado levemente a la derecha por las astillas izq.)
    text_x = int(round((width - text_w) * 0.5 + 5)) - bbox[0]
    text_y = int(round((height - text_h) * 0.5 + 1)) - bbox[1]

    # Engrosar 1 px para igualar el peso visual robusto de PLAY / RECORDS / EXIT
    for ox, oy in ((0, 0), (1, 0), (0, 1), (1, 1)):
        mdraw.text((text_x + ox, text_y + oy), text, fill=255, font=font)

    # Sombra/relieve inferior oscuro (igual que los botones originales)
    shadow_layer = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    shadow_color = (20, 62, 16, 220) if not selected else (24, 78, 16, 235)
    shadow_mask = mask.transform(mask.size, Image.Transform.AFFINE, (1, 0, -2, 0, 1, -2))
    shadow_layer.paste(shadow_color, (0, 0), shadow_mask)

    if selected:
        # Borde exterior brillante verde-dorado nitido (2 px) identico a play-sel / records-sel
        outer_glow = mask.filter(ImageFilter.MaxFilter(5))
        inner_glow = mask.filter(ImageFilter.MaxFilter(3))
        glow_layer = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        glow_layer.paste((165, 228, 30, 185), (0, 0), outer_glow)
        glow_layer.paste((224, 248, 72, 245), (0, 0), inner_glow)
        canvas = Image.alpha_composite(canvas, glow_layer)

        # Flechas sutiles de seleccion a los costados de la tabla
        arrow_layer = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        adraw = ImageDraw.Draw(arrow_layer)
        cy = height // 2 + 1
        left_pts = [(13, cy - 6), (20, cy), (13, cy + 6), (13, cy + 3), (16, cy), (13, cy - 3)]
        right_pts = [(152, cy - 6), (145, cy), (152, cy + 6), (152, cy + 3), (149, cy), (152, cy - 3)]
        adraw.polygon(left_pts, fill=(248, 246, 110, 250), outline=(44, 76, 18, 255))
        adraw.polygon(right_pts, fill=(248, 246, 110, 250), outline=(44, 76, 18, 255))
        canvas = Image.alpha_composite(canvas, arrow_layer)
    else:
        # Borde oscuro sutil en estado no seleccionado para lectura limpia sobre madera
        dark_outline = mask.filter(ImageFilter.MaxFilter(3))
        outline_layer = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        outline_layer.paste((24, 44, 18, 185), (0, 0), dark_outline)
        canvas = Image.alpha_composite(canvas, outline_layer)

    canvas = Image.alpha_composite(canvas, shadow_layer)

    # Relleno principal del texto con degradado vertical sutil estilo musgo/dorado
    text_layer = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    tpx = text_layer.load()
    mpx = mask.load()
    y_top = max(0, text_y + bbox[1])
    y_bot = min(height - 1, text_y + bbox[3] + 1)
    span = max(1, y_bot - y_top)

    for y in range(height):
        t = max(0.0, min(1.0, (y - y_top) / span))
        if selected:
            # De verde musgo luminoso/dorado arriba a verde bosque intenso abajo
            r = int(135 * (1.0 - t) + 42 * t)
            g = int(218 * (1.0 - t) + 148 * t)
            b = int(42 * (1.0 - t) + 22 * t)
        else:
            # De verde musgo apagado a verde oscuro (identico a records-unsel / play-unsel)
            r = int(64 * (1.0 - t) + 34 * t)
            g = int(146 * (1.0 - t) + 104 * t)
            b = int(32 * (1.0 - t) + 22 * t)
        for x in range(width):
            if mpx[x, y] > 0:
                tpx[x, y] = (r, g, b, 255)

    canvas = Image.alpha_composite(canvas, text_layer)
    return canvas


def main() -> None:
    plank = extract_clean_wood_plank()
    sel_img = render_controls_button(plank, selected=True)
    unsel_img = render_controls_button(plank, selected=False)

    sel_path = MENU_TILES_DIR / "controls-sel.png"
    unsel_path = MENU_TILES_DIR / "controls-unsel.png"
    sel_img.save(sel_path)
    unsel_img.save(unsel_path)
    print(f"Generado: {sel_path} ({sel_img.size[0]}x{sel_img.size[1]})")
    print(f"Generado: {unsel_path} ({unsel_img.size[0]}x{unsel_img.size[1]})")


if __name__ == "__main__":
    main()
