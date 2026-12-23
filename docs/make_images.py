"""Renders the documentation images from real firmware output.

- lcd-screens.png : the 16x2 text of each screen, taken from the host harness
  (tests/host/dump_screens.cpp), drawn with an HD44780-like panel look.
- wiring-diagram.png : connection diagram built from config.h pin numbers.
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "images")
FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
FONT_REG = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
FONT_SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

LCD_BG = (154, 186, 101)
LCD_FG = (26, 40, 16)
LCD_BEZEL = (38, 44, 38)


def load(path, size):
    return ImageFont.truetype(path, size)


def lcd_panel(lines, font, cols=16, rows=2, pad=18):
    cw, ch = font.getbbox("M")[2], font.getbbox("M")[3] + 6
    w = cols * cw + pad * 2
    h = rows * ch + pad * 2
    img = Image.new("RGB", (w + 12, h + 12), LCD_BEZEL)
    d = ImageDraw.Draw(img)
    d.rectangle([6, 6, w + 5, h + 5], fill=LCD_BG)
    for r, text in enumerate(lines):
        d.text((pad + 6, pad + 6 + r * ch), text.ljust(cols)[:cols], font=font, fill=LCD_FG)
    return img


SCREENS = os.path.join(HERE, "screens.txt")


def screens_image(path):
    rows = []
    for line in open(path, encoding="utf-8"):
        if not line.strip():
            continue
        name, l0, l1 = line.rstrip("\n").split("|")
        rows.append((name, [l0, l1]))

    font = load(FONT_BOLD, 26)
    label_font = load(FONT_SANS, 20)
    panel_w, panel_h = lcd_panel(["M" * 16, "M" * 16], font).size
    cols = 3
    rows_n = (len(rows) + cols - 1) // cols
    gap_x, gap_y = 40, 54
    W = cols * panel_w + (cols + 1) * gap_x
    H = rows_n * (panel_h + gap_y) + gap_y
    img = Image.new("RGB", (W, H), (245, 246, 248))
    d = ImageDraw.Draw(img)
    for i, (name, lines) in enumerate(rows):
        cx = gap_x + (i % cols) * (panel_w + gap_x)
        cy = gap_y + (i // cols) * (panel_h + gap_y)
        img.paste(lcd_panel(lines, font), (cx, cy))
        d.text((cx, cy + panel_h + 12), name.replace("_", " "), font=label_font,
               fill=(60, 64, 72))
    img.save(os.path.join(OUT, "lcd-screens.png"))
    return img.size


def wiring_image():
    W, H = 1720, 1500
    img = Image.new("RGB", (W, H), (250, 250, 252))
    d = ImageDraw.Draw(img)
    title = load(FONT_SANS, 34)
    h2 = load(FONT_SANS, 23)
    mono = load(FONT_REG, 20)
    mono_b = load(FONT_BOLD, 20)

    d.text((48, 32), "Smart Watch prototype - connection diagram", font=title,
           fill=(24, 30, 44))
    d.text((48, 76),
           "Pin numbers come from firmware/smart_watch/config.h. "
           "Target: Arduino Uno (ATmega328P).",
           font=mono, fill=(90, 96, 110))

    links = [
        ("D7", "lcd", "RS", (60, 90, 160)),
        ("D6", "lcd", "E", (60, 90, 160)),
        ("D5", "lcd", "D4", (60, 90, 160)),
        ("D4", "lcd", "D5", (60, 90, 160)),
        ("D3", "lcd", "D6", (60, 90, 160)),
        ("D2", "lcd", "D7", (60, 90, 160)),
        ("D9", "buzzer", "+", (170, 100, 40)),
        ("D8", "buttons", "RESET", (40, 120, 90)),
        ("D10", "buttons", "NOTIFY", (40, 120, 90)),
        ("D11", "buttons", "STEP", (40, 120, 90)),
        ("A5", "buttons", "SCREEN", (40, 120, 90)),
        ("A0", "lm35", "OUT", (140, 60, 130)),
    ]

    part_meta = {
        "lcd": ("LCD 16x2 (HD44780)", "4-bit parallel mode"),
        "buzzer": ("Buzzer", "active buzzer, 5 V"),
        "buttons": ("4x push button", "one side to +5V, 10k pull-down"),
        "lm35": ("LM35 temperature sensor", "10 mV per degree C"),
    }

    ys = []
    y = 230
    previous_part = None
    for _, part, _, _ in links:
        if previous_part is not None and part != previous_part:
            y += 84
        ys.append(y)
        y += 56
        previous_part = part

    ax, aw = 110, 300
    ay = 120
    ah = ys[-1] + 80 - ay
    px, pw = 1120, 440

    groups = {}
    for i, (_, part, terminal, colour) in enumerate(links):
        groups.setdefault(part, []).append(i)

    for part, indexes in groups.items():
        y0 = ys[indexes[0]] - 112
        y1 = ys[indexes[-1]] + 30
        d.rounded_rectangle([px, y0, px + pw, y1], radius=12, fill=(240, 241, 245),
                            outline=(80, 84, 96), width=3)
        name, sub = part_meta[part]
        d.text((px + 18, y0 + 12), name, font=h2, fill=(30, 34, 46))
        d.text((px + 18, y0 + 44), sub, font=mono, fill=(96, 100, 112))

    d.rounded_rectangle([ax, ay, ax + aw, ay + ah], radius=16, fill=(232, 240, 233),
                        outline=(70, 90, 70), width=3)
    d.text((ax + 22, ay + 18), "ARDUINO UNO", font=h2, fill=(30, 60, 40))
    d.text((ax + 22, ay + 50), "ATmega328P @ 16 MHz", font=mono, fill=(70, 90, 70))

    for i, (pin, part, terminal, colour) in enumerate(links):
        y = ys[i]
        d.rectangle([ax + aw - 96, y - 18, ax + aw - 12, y + 18], fill=(255, 255, 255),
                    outline=(70, 90, 70), width=2)
        d.text((ax + aw - 86, y - 12), pin, font=mono_b, fill=(20, 40, 25))
        d.line([(ax + aw - 12, y), (px - 8, y)], fill=colour, width=3)
        d.text((ax + aw + 26, y - 29), terminal, font=mono, fill=colour)
        d.ellipse([px - 9, y - 9, px + 9, y + 9], fill=colour)
        d.text((px + 20, y - 12), terminal, font=mono_b, fill=colour)

    note_y = ay + ah + 40
    note_w = 700
    d.rounded_rectangle([ax, note_y, ax + note_w, note_y + 152], radius=12,
                        fill=(248, 246, 236), outline=(150, 140, 100), width=3)
    d.text((ax + 18, note_y + 14), "POWER", font=h2, fill=(90, 80, 40))
    for i, txt in enumerate([
        "LCD VDD, LM35 VCC, button common -> +5V",
        "LCD VSS/VO, LM35 GND, buzzer -, pull-downs -> GND",
        "LCD backlight (A/K) not wired in the simulation",
    ]):
        d.text((ax + 18, note_y + 52 + i * 30), txt, font=mono, fill=(80, 74, 52))

    footer_y = note_y + 190
    d.text((48, footer_y),
           "Buttons read HIGH = pressed in this build, matching PICSimLab's push-button part.",
           font=mono, fill=(100, 106, 118))
    d.text((48, footer_y + 28),
           "On a real board wire them to GND and set BUTTONS_ACTIVE_LOW = 1 in config.h.",
           font=mono, fill=(100, 106, 118))
    d.text((48, footer_y + 56),
           "This is a connection diagram, not a photo: the prototype only ever ran in simulation.",
           font=mono, fill=(100, 106, 118))

    img.save(os.path.join(OUT, "wiring-diagram.png"))
    return img.size


if __name__ == "__main__":
    print("lcd-screens.png", screens_image(SCREENS))
    print("wiring-diagram.png", wiring_image())
