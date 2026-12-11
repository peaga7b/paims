import cairo, math, io
from PIL import Image

def draw(S):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, S, S)
    c = cairo.Context(s)
    k = S / 256.0
    # fundo: quadrado arredondado preto-azulado
    r = 56 * k; m = 6 * k
    c.new_sub_path()
    c.arc(S - m - r, m + r, r, -math.pi / 2, 0)
    c.arc(S - m - r, S - m - r, r, 0, math.pi / 2)
    c.arc(m + r, S - m - r, r, math.pi / 2, math.pi)
    c.arc(m + r, m + r, r, math.pi, 1.5 * math.pi)
    c.close_path()
    g = cairo.LinearGradient(0, 0, 0, S)
    g.add_color_stop_rgb(0, 0.05, 0.08, 0.14)
    g.add_color_stop_rgb(1, 0.01, 0.02, 0.04)
    c.set_source(g); c.fill_preserve()
    c.set_source_rgba(0.18, 0.51, 0.97, 0.55); c.set_line_width(max(1, 4 * k)); c.stroke()
    cx = cy = S / 2
    # anel da mira com 4 aberturas
    c.set_source_rgb(0.18, 0.51, 0.97)
    c.set_line_width(max(1.5, 14 * k))
    R = 88 * k
    gap = 0.32
    for i in range(4):
        a0 = i * math.pi / 2 + gap; a1 = (i + 1) * math.pi / 2 - gap
        c.new_sub_path(); c.arc(cx, cy, R, a0, a1); c.stroke()
    # traços da mira
    if S >= 32:
        c.set_line_width(max(1.5, 12 * k))
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            c.move_to(cx + dx * (R - 26 * k), cy + dy * (R - 26 * k))
            c.line_to(cx + dx * (R + 26 * k), cy + dy * (R + 26 * k))
        c.stroke()
    # letra P
    c.select_font_face("DejaVu Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    fs = (118 if S >= 32 else 150) * k
    c.set_font_size(fs)
    xb, yb, w, h, xa, ya = c.text_extents("P")
    c.move_to(cx - w / 2 - xb, cy - h / 2 - yb)
    c.set_source_rgb(0.95, 0.97, 1.0)
    c.show_text("P")
    # apóstrofo azul claro
    if S >= 48:
        c.set_source_rgb(0.49, 0.77, 1.0)
        c.set_font_size(fs * 0.55)
        c.move_to(cx + w / 2 + 2 * k, cy - h / 2 + fs * 0.32)
        c.show_text("’")
    buf = io.BytesIO(); s.write_to_png(buf); buf.seek(0)
    return Image.open(buf).convert("RGBA")

sizes = [256, 128, 64, 48, 32, 24, 16]
imgs = [draw(n) for n in sizes]
imgs[0].save("paims.ico", format="ICO", sizes=[(n, n) for n in sizes], append_images=imgs[1:])
imgs[0].save("paims_256.png")
prev = Image.new("RGBA", (256 + 128 + 64 + 48 + 32 + 24 + 16 + 80, 256), (30, 30, 30, 255))
x = 10
for im in imgs:
    prev.paste(im, (x, 256 - im.height), im); x += im.width + 10
prev.save("icon_preview.png")
print("ok")
