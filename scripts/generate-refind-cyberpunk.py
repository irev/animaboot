#!/usr/bin/env python3
"""
Clean Futuristic Sci-Fi (Glassmorphism) rEFInd Theme Generator for AnimaBoot.

Reads distro definitions from assets/distros.conf and white-silhouette logos
from assets/logos/<id>.png, then generates a clean frosted-glass & thin-line
HUD theme under themes/refind/cyberpunk-hud/:
  - background.png (1920x1080 dark atmospheric glass HUD)
  - selection_big.png (288x288) & selection_small.png (64x64)
  - font.png (1344x26 monospace 96-glyph bitmap sheet)
  - icons/os_<distro>.png for all 26 OS entries in assets/distros.conf
  - icons/func_firmware.png, func_reset.png, func_shutdown.png, tool_shell.png
"""

import colorsys
import math
import os
import random
import shutil
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

REPO_ROOT = Path(__file__).resolve().parent.parent
DISTROS_CONF = REPO_ROOT / "assets" / "distros.conf"
REPO_LOGOS_DIR = REPO_ROOT / "assets" / "logos"
OUT_DIR = REPO_ROOT / "themes" / "refind" / "cyberpunk-hud"
ICONS_DIR = OUT_DIR / "icons"
SCREENSHOT_PATH = REPO_ROOT / "docs" / "screenshots" / "cyberpunk-hud.png"
DISTROS_PREVIEW_PATH = REPO_ROOT / "docs" / "screenshots" / "cyberpunk-hud-distros.png"

# --- Palet Clean Futuristic Sci-Fi ---
BG_COLOR = (10, 15, 24, 255)          # #0a0f18
ORANGE = (255, 123, 0, 255)           # #ff7b00
ORANGE_BRIGHT = (255, 198, 130, 255)
CYAN = (0, 240, 255, 255)             # #00f0ff
CYAN_BRIGHT = (195, 252, 255, 255)
WHITE_SOFT = (228, 240, 252, 230)
TEXT_MUTED = (135, 165, 195, 195)

NEON_OVERRIDES = {
    "ubuntu": ("#ff7b00", "UBUNTU  //  OS"),
    "windows": ("#00f0ff", "WINDOWS  //  CORE"),
    "rhel": ("#ff334b", "RHEL  //  ENTERPRISE"),
    "centos": ("#d848bd", "CENTOS  //  STREAM"),
    "gentoo": ("#9482ff", "GENTOO  //  SOURCE"),
    "void": ("#3ce69e", "VOID  //  RUNIT"),
    "opensuse-tumbleweed": ("#7be835", "OPENSUSE  //  TW"),
    "opensuse-leap": ("#7be835", "OPENSUSE  //  LEAP"),
    "opensuse-slowroll": ("#7be835", "OPENSUSE  //  SLOW"),
    "linuxmint": ("#8be043", "MINT  //  OS"),
    "elementary": ("#64c8ff", "ELEMENTARY  //  OS"),
    "endeavouros": ("#a66bff", "ENDEAVOUR  //  OS"),
    "linux": ("#ffd238", "LINUX  //  KERNEL"),
}

REFIND_ALIASES = {
    "windows": ["os_win.png", "os_win8.png"],
    "rhel": ["os_rhel.png", "os_redhat.png"],
    "pop": ["os_pop.png", "os_popos.png"],
    "opensuse-tumbleweed": ["os_opensuse-tumbleweed.png", "os_opensuse.png", "os_suse.png"],
}


def find_mono_font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    candidates = (
        [
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
            "/usr/share/fonts/truetype/noto/NotoSansMono-Bold.ttf",
        ]
        if bold
        else [
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
            "/usr/share/fonts/truetype/noto/NotoSansMono-Regular.ttf",
        ]
    )
    for path in candidates:
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def hex_to_rgba(hex_color: str, alpha: int = 255) -> tuple[int, int, int, int]:
    h = hex_color.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), alpha)


def make_neon_pair(hex_color: str) -> tuple[tuple[int, int, int, int], tuple[int, int, int, int]]:
    r, g, b, _ = hex_to_rgba(hex_color)
    h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
    neon_r, neon_g, neon_b = colorsys.hsv_to_rgb(h, max(s, 0.70), max(v, 0.92))
    bright_r, bright_g, bright_b = colorsys.hsv_to_rgb(h, max(s * 0.35, 0.20), 1.0)
    primary = (int(neon_r * 255), int(neon_g * 255), int(neon_b * 255), 255)
    bright = (int(bright_r * 255), int(bright_g * 255), int(bright_b * 255), 255)
    return primary, bright


def chamfer_poly(x0: float, y0: float, x1: float, y1: float, cut: float):
    """Mengembalikan 8 titik persegi bersudut miring presisi."""
    return [
        (x0 + cut, y0),
        (x1 - cut, y0),
        (x1, y0 + cut),
        (x1, y1 - cut),
        (x1 - cut, y1),
        (x0 + cut, y1),
        (x0, y1 - cut),
        (x0, y0 + cut),
    ]


def draw_precision_corners(
    draw: ImageDraw.ImageDraw,
    x0: float,
    y0: float,
    x1: float,
    y1: float,
    cut: float,
    arm: float,
    color: tuple[int, int, int, int],
    width: int = 2,
):
    """Menggambar aksen siku hairline presisi di keempat sudut miring."""
    draw.line([(x0, y0 + cut + arm), (x0, y0 + cut), (x0 + cut, y0), (x0 + cut + arm, y0)], fill=color, width=width)
    draw.line([(x1 - cut - arm, y0), (x1 - cut, y0), (x1, y0 + cut), (x1, y0 + cut + arm)], fill=color, width=width)
    draw.line([(x1, y1 - cut - arm), (x1, y1 - cut), (x1 - cut, y1), (x1 - cut - arm, y1)], fill=color, width=width)
    draw.line([(x0 + cut + arm, y1), (x0 + cut, y1), (x0, y1 - cut), (x0, y1 - cut - arm)], fill=color, width=width)


def build_frosted_glass_panel(
    size: tuple[int, int],
    box: tuple[float, float, float, float],
    cut: float,
    accent: tuple[int, int, int, int],
    fill_alpha: int = 148,
    border_alpha: int = 135,
    grain_seed: int = 42,
) -> Image.Image:
    """
    Membuat panel glassmorphism (frosted glass) dengan:
    - Dasar kaca semi-transparan + gradien kilau halus
    - Micro-frost grain agar terasa seperti kaca buram
    - Specular highlight 1px pada sisi atas & kiri
    - Garis border presisi tipis 1px
    """
    W, H = size
    x0, y0, x1, y1 = box
    poly = chamfer_poly(x0, y0, x1, y1, cut)

    # Mask bentuk poligon kaca
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).polygon(poly, fill=255)

    # Gradien vertikal halus kaca (lebih terang di atas, lebih dalam di bawah)
    glass = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glass)
    h_span = max(1, int(y1 - y0))
    for i in range(h_span):
        t = i / h_span
        r = int(20 + (1.0 - t) * 14 + accent[0] * 0.04)
        g = int(30 + (1.0 - t) * 16 + accent[1] * 0.04)
        b = int(46 + (1.0 - t) * 20 + accent[2] * 0.05)
        a = int(fill_alpha + (1.0 - t) * 24)
        yy = int(y0) + i
        gd.line([(x0, yy), (x1, yy)], fill=(min(r, 255), min(g, 255), min(b, 255), min(a, 235)), width=1)

    # Frost grain tipis (tekstur kaca buram)
    rng = random.Random(grain_seed)
    frost = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    px = frost.load()
    for yy in range(int(y0), int(y1), 2):
        for xx in range(int(x0), int(x1), 2):
            v = rng.randint(205, 255)
            alpha = rng.randint(4, 14)
            px[xx, yy] = (v, v, 255, alpha)
    frost = frost.filter(ImageFilter.GaussianBlur(0.6))
    glass.alpha_composite(frost)

    # Potong sesuai chamfer polygon
    clipped = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    clipped.paste(glass, (0, 0), mask)

    # Specular highlight kaca di tepi atas & kiri (1px presisi)
    spec = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(spec)
    sd.line([(x0 + cut, y0 + 1), (x1 - cut, y0 + 1)], fill=(255, 255, 255, 85), width=1)
    sd.line([(x0 + 1, y0 + cut), (x0 + cut, y0 + 1)], fill=(255, 255, 255, 65), width=1)
    sd.line([(x0 + 1, y0 + cut), (x0 + 1, y1 - cut)], fill=(255, 255, 255, 36), width=1)
    clipped.alpha_composite(spec)

    # Border luar presisi 1px
    bd = ImageDraw.Draw(clipped)
    bd.polygon(poly, outline=(accent[0], accent[1], accent[2], border_alpha), width=1)
    return clipped


def soft_glow(base: Image.Image, draw_fn, blur: float = 8.0, alpha_scale: float = 0.50):
    """Menambahkan pendaran halus (clean neon) tanpa bloom berlebihan."""
    glow_layer = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw_fn(ImageDraw.Draw(glow_layer))
    blurred = glow_layer.filter(ImageFilter.GaussianBlur(blur))
    if alpha_scale < 1.0:
        r, g, b, a = blurred.split()
        a = a.point(lambda p: int(p * alpha_scale))
        blurred = Image.merge("RGBA", (r, g, b, a))
    base.alpha_composite(blurred)
    base.alpha_composite(glow_layer)


def tint_silhouette(logo_path: Path, size: int, color: tuple[int, int, int, int]) -> Image.Image:
    src = Image.open(logo_path).convert("RGBA").resize((size, size), Image.Resampling.LANCZOS)
    alpha = src.getchannel("A")
    tinted = Image.new("RGBA", (size, size), color[:3] + (0,))
    tinted.putalpha(alpha)
    return tinted


def parse_distros() -> list[tuple[str, str, str]]:
    distros = []
    for raw in DISTROS_CONF.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) >= 3:
            distros.append((parts[0], parts[1], parts[2]))
    return distros


def generate_background():
    W, H = 1920, 1080
    img = Image.new("RGBA", (W, H), BG_COLOR)

    # 1. Cahaya atmosferik lembut agar panel frosted glass terasa berdimensi
    ambient = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ad = ImageDraw.Draw(ambient)
    ad.ellipse((220, 140, 1020, 940), fill=(255, 123, 0, 38))
    ad.ellipse((900, 140, 1700, 940), fill=(0, 240, 255, 38))
    ad.ellipse((620, 280, 1300, 820), fill=(40, 110, 210, 24))
    ambient = ambient.filter(ImageFilter.GaussianBlur(140))
    img.alpha_composite(ambient)

    # 2. Micro-grid sangat halus (1px low-alpha)
    grid = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(grid)
    for x in range(0, W, 80):
        gd.line([(x, 0), (x, H)], fill=(120, 180, 220, 14), width=1)
    for y in range(0, H, 80):
        gd.line([(0, y), (W, y)], fill=(120, 180, 220, 14), width=1)
    img.alpha_composite(grid)

    font_title = find_mono_font(28, bold=True)
    font_sub = find_mono_font(15, bold=True)
    font_tiny = find_mono_font(13, bold=False)

    # 3. Panel Glassmorphism: Header bar, Telemetry pill, & Bottom hint bar
    header_glass = build_frosted_glass_panel((W, H), (44, 30, 1480, 92), 14, CYAN, fill_alpha=125, border_alpha=95, grain_seed=11)
    telem_glass = build_frosted_glass_panel((W, H), (1504, 30, W - 44, 126), 14, CYAN, fill_alpha=130, border_alpha=100, grain_seed=12)
    status_glass = build_frosted_glass_panel((W, H), (44, 108, 324, 140), 8, ORANGE, fill_alpha=120, border_alpha=110, grain_seed=13)
    hint_glass = build_frosted_glass_panel((W, H), (540, H - 86, W - 540, H - 38), 12, CYAN, fill_alpha=135, border_alpha=115, grain_seed=14)
    wf_glass = build_frosted_glass_panel((W, H), (44, H - 120, 380, H - 38), 10, ORANGE, fill_alpha=115, border_alpha=85, grain_seed=15)
    hg_glass = build_frosted_glass_panel((W, H), (W - 380, H - 120, W - 44, H - 38), 10, CYAN, fill_alpha=115, border_alpha=85, grain_seed=16)

    for layer in (header_glass, telem_glass, status_glass, hint_glass, wf_glass, hg_glass):
        img.alpha_composite(layer)

    # 4. Garis presisi tipis (hairline chrome, reticle, dan tipografi bersih)
    def draw_precision_hud(d: ImageDraw.ImageDraw):
        # Bingkai presisi luar 1px + sudut tipis
        d.polygon(chamfer_poly(22, 18, W - 22, H - 18, 22), outline=(0, 240, 255, 55), width=1)
        draw_precision_corners(d, 22, 18, W - 22, H - 18, 22, 34, (0, 240, 255, 165), width=2)

        # Garis sumbu horizontal tengah tipis di sisi kiri & kanan
        d.line([(44, H // 2), (160, H // 2)], fill=(255, 123, 0, 95), width=1)
        d.line([(W - 160, H // 2), (W - 44, H // 2)], fill=(0, 240, 255, 95), width=1)
        d.ellipse((158, H // 2 - 3, 164, H // 2 + 3), fill=ORANGE)
        d.ellipse((W - 164, H // 2 - 3, W - 158, H // 2 + 3), fill=CYAN)

        # Teks Header
        d.text((68, 45), "SYSTEM BOOT MANAGER", font=font_title, fill=WHITE_SOFT)
        d.text((418, 45), "//  CYBERNETIC HUD", font=font_title, fill=CYAN_BRIGHT)

        # Status badge
        d.text((64, 115), "SYS.STATUS : NOMINAL", font=font_sub, fill=ORANGE_BRIGHT)

        # Panel telemetri kanan atas
        d.text((1526, 44), "UEFI-x64  //  TELEMETRY", font=font_tiny, fill=CYAN_BRIGHT)
        d.text((1526, 68), "MEM : ECC_OK   BUS : NVMe", font=font_tiny, fill=TEXT_MUTED)
        # Progress hairline tipis
        d.line([(1526, 102), (W - 68, 102)], fill=(0, 240, 255, 65), width=1)
        d.line([(1526, 102), (W - 140, 102)], fill=CYAN, width=2)

        # Sparkline halus kiri bawah (oranye, 1.5px)
        d.text((62, H - 110), "KERNEL_SIGNAL", font=font_tiny, fill=ORANGE_BRIGHT)
        pts = []
        for x in range(62, 362, 6):
            t = (x - 62) / 24.0
            y = (H - 64) + math.sin(t * 2.0) * 13 * math.cos(t * 0.4)
            pts.append((x, y))
        d.line(pts, fill=ORANGE, width=2)

        # Garis equalizer halus kanan bawah (cyan, tipis)
        d.text((W - 362, H - 110), "IO_BANDWIDTH", font=font_tiny, fill=CYAN_BRIGHT)
        for i in range(22):
            bh = int(6 + 26 * abs(math.sin(i * 0.55)))
            bx = W - 362 + i * 14
            d.line([(bx, H - 52), (bx, H - 52 - bh)], fill=CYAN, width=2)

        # Hint bar tengah bawah
        hint = "ARROWS  SELECT   |   ENTER  BOOT   |   F2  OPTIONS   |   ESC  REFRESH"
        bbox = d.textbbox((0, 0), hint, font=font_sub)
        tw = bbox[2] - bbox[0]
        d.text(((W - tw) // 2, H - 70), hint, font=font_sub, fill=CYAN_BRIGHT)

    soft_glow(img, draw_precision_hud, blur=5.0, alpha_scale=0.35)
    img.convert("RGB").save(OUT_DIR / "background.png", "PNG")


def generate_distro_card(distro_id: str, title: str, accent_hex: str):
    """Membuat kartu frosted glass 512x512 dengan garis presisi tipis untuk distro."""
    S = 512
    cx, cy = S // 2, S // 2 + 8

    if distro_id in NEON_OVERRIDES:
        override_hex, card_label = NEON_OVERRIDES[distro_id]
        neon, bright = make_neon_pair(override_hex)
    else:
        neon, bright = make_neon_pair(accent_hex)
        short = title.replace(" Linux", "").upper()
        card_label = f"{short}  //  OS"

    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))

    # 1. Cahaya latar lembut di balik kaca
    back_aura = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ad = ImageDraw.Draw(back_aura)
    ad.ellipse((cx - 135, cy - 135, cx + 135, cy + 135), fill=(neon[0], neon[1], neon[2], 42))
    img.alpha_composite(back_aura.filter(ImageFilter.GaussianBlur(42)))

    # 2. Panel frosted glass (glassmorphism)
    glass_card = build_frosted_glass_panel(
        (S, S),
        (32, 32, S - 32, S - 32),
        cut=28,
        accent=neon,
        fill_alpha=155,
        border_alpha=140,
        grain_seed=sum(ord(c) for c in distro_id),
    )
    img.alpha_composite(glass_card)

    # 3. Garis presisi tipis: corner ticks + cincin reticle hairline + garis pemisah halus
    def draw_precision_overlay(d: ImageDraw.ImageDraw):
        draw_precision_corners(d, 32, 32, S - 32, S - 32, 28, 34, bright, width=2)

        # Cincin presisi tipis 1px di sekeliling emblem + 4 crosshair ticks
        r_outer = 122
        r_inner = 104
        d.ellipse((cx - r_outer, cy - r_outer, cx + r_outer, cy + r_outer), outline=(neon[0], neon[1], neon[2], 95), width=1)
        d.ellipse((cx - r_inner, cy - r_inner, cx + r_inner, cy + r_inner), outline=(255, 255, 255, 45), width=1)

        tick = 14
        d.line([(cx - r_outer - tick, cy), (cx - r_outer + 4, cy)], fill=bright, width=1)
        d.line([(cx + r_outer - 4, cy), (cx + r_outer + tick, cy)], fill=bright, width=1)
        d.line([(cx, cy - r_outer - tick), (cx, cy - r_outer + 4)], fill=bright, width=1)
        d.line([(cx, cy + r_outer - 4), (cx, cy + r_outer + tick)], fill=bright, width=1)

        # Garis pemisah header & footer presisi 1px
        d.line([(72, 92), (S - 72, 92)], fill=(255, 255, 255, 42), width=1)
        d.line([(96, S - 82), (S - 96, S - 82)], fill=(neon[0], neon[1], neon[2], 70), width=1)

    soft_glow(img, draw_precision_overlay, blur=4.0, alpha_scale=0.35)

    # 4. Emblem dari assets/logos/<id>.png dengan neon glow lembut & inti tajam
    logo_file = REPO_LOGOS_DIR / f"{distro_id}.png"
    if logo_file.exists():
        emblem_size = 158
        pos = (cx - emblem_size // 2, cy - emblem_size // 2)
        glow_emblem = tint_silhouette(logo_file, emblem_size, neon)
        core_emblem = tint_silhouette(logo_file, emblem_size, bright)

        emblem_layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        emblem_layer.alpha_composite(glow_emblem, pos)
        img.alpha_composite(emblem_layer.filter(ImageFilter.GaussianBlur(14.0)))
        img.alpha_composite(core_emblem, pos)

    # 5. Tipografi monospace rapi
    font_lbl = find_mono_font(19, bold=True)
    font_foot = find_mono_font(13, bold=False)
    d_txt = ImageDraw.Draw(img)

    tb = d_txt.textbbox((0, 0), card_label, font=font_lbl)
    d_txt.text(((S - (tb[2] - tb[0])) // 2, 54), card_label, font=font_lbl, fill=WHITE_SOFT)

    foot_txt = f"NODE:{distro_id.upper()}  //  ACTIVE"
    fb = d_txt.textbbox((0, 0), foot_txt, font=font_foot)
    d_txt.text(((S - (fb[2] - fb[0])) // 2, S - 68), foot_txt, font=font_foot, fill=(bright[0], bright[1], bright[2], 210))

    filenames = REFIND_ALIASES.get(distro_id, [f"os_{distro_id}.png"])
    primary_path = ICONS_DIR / filenames[0]
    img.save(primary_path, "PNG")
    for alias in filenames[1:]:
        shutil.copyfile(primary_path, ICONS_DIR / alias)


def generate_tool_icons():
    """Ikon utilitas baris bawah bergaya frosted glass & garis presisi 1px."""
    S = 128
    tools = [
        ("func_firmware.png", "settings.png", CYAN, CYAN_BRIGHT),
        ("func_reset.png", "restart.png", ORANGE, ORANGE_BRIGHT),
        ("func_shutdown.png", "power.png", (255, 72, 102, 255), (255, 190, 202, 255)),
    ]
    for idx, (out_name, src_name, neon, bright) in enumerate(tools):
        img = build_frosted_glass_panel((S, S), (10, 10, S - 10, S - 10), 14, neon, fill_alpha=150, border_alpha=150, grain_seed=100 + idx)
        src_path = REPO_LOGOS_DIR / src_name
        if src_path.exists():
            layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
            layer.alpha_composite(tint_silhouette(src_path, 62, neon), (33, 33))
            img.alpha_composite(layer.filter(ImageFilter.GaussianBlur(7.0)))
            img.alpha_composite(tint_silhouette(src_path, 62, bright), (33, 33))
        img.save(ICONS_DIR / out_name, "PNG")

    shell_img = build_frosted_glass_panel((S, S), (10, 10, S - 10, S - 10), 14, CYAN, fill_alpha=150, border_alpha=150, grain_seed=104)
    font_sh = find_mono_font(40, bold=True)
    soft_glow(shell_img, lambda d: d.text((36, 40), ">_", font=font_sh, fill=CYAN_BRIGHT), blur=5.0, alpha_scale=0.5)
    shell_img.save(ICONS_DIR / "tool_shell.png", "PNG")


def generate_selection_frames():
    # selection_big.png: 288x288 (garis presisi tipis & corner lock-on)
    S = 288
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))

    def draw_sel(d: ImageDraw.ImageDraw):
        outer = chamfer_poly(8, 8, S - 8, S - 8, 20)
        d.polygon(outer, outline=(0, 240, 255, 115), width=1)
        draw_precision_corners(d, 8, 8, S - 8, S - 8, 20, 28, CYAN_BRIGHT, width=2)
        mid = S // 2
        d.line([(mid - 18, 8), (mid + 18, 8)], fill=ORANGE_BRIGHT, width=2)
        d.line([(mid - 18, S - 8), (mid + 18, S - 8)], fill=ORANGE_BRIGHT, width=2)
        d.line([(3, mid), (13, mid)], fill=CYAN_BRIGHT, width=2)
        d.line([(S - 13, mid), (S - 3, mid)], fill=CYAN_BRIGHT, width=2)

    soft_glow(img, draw_sel, blur=5.0, alpha_scale=0.45)
    img.save(OUT_DIR / "selection_big.png", "PNG")

    # selection_small.png: 64x64
    SS = 64
    simg = Image.new("RGBA", (SS, SS), (0, 0, 0, 0))
    soft_glow(
        simg,
        lambda d: draw_precision_corners(d, 4, 4, SS - 4, SS - 4, 7, 10, CYAN_BRIGHT, width=2),
        blur=3.0,
        alpha_scale=0.45,
    )
    simg.save(OUT_DIR / "selection_small.png", "PNG")


def generate_refind_font():
    cell_w, cell_h = 14, 26
    num_glyphs = 96
    img = Image.new("RGBA", (cell_w * num_glyphs, cell_h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    font = find_mono_font(19, bold=True)

    for i in range(num_glyphs):
        ch = chr(32 + i) if i < 95 else "?"
        x_base = i * cell_w
        bbox = draw.textbbox((0, 0), ch, font=font)
        gw = bbox[2] - bbox[0]
        gh = bbox[3] - bbox[1]
        gx = x_base + (cell_w - gw) // 2 - bbox[0]
        gy = (cell_h - gh) // 2 - bbox[1] - 1
        draw.text((gx + 1, gy + 1), ch, font=font, fill=(0, 24, 38, 175))
        draw.text((gx, gy), ch, font=font, fill=CYAN_BRIGHT)

    img.save(OUT_DIR / "font.png", "PNG")


def draw_bitmap_text_centered(canvas: Image.Image, font_sheet: Image.Image, text: str, cy: int):
    """Merender teks menggunakan sprite-sheet font.png rEFInd tepat di tengah layar."""
    cell_w = font_sheet.width // 96
    cell_h = font_sheet.height
    total_w = len(text) * cell_w
    start_x = (canvas.width - total_w) // 2
    for idx, ch in enumerate(text):
        code = ord(ch)
        glyph_idx = code - 32 if 32 <= code <= 126 else 95
        glyph = font_sheet.crop((glyph_idx * cell_w, 0, (glyph_idx + 1) * cell_w, cell_h))
        canvas.alpha_composite(glyph, (start_x + idx * cell_w, cy))


def generate_preview_screenshots(distros: list[tuple[str, str, str]]):
    """Membuat screenshot preview 1920x1080 dan showcase logo seluruh distro."""
    SCREENSHOT_PATH.parent.mkdir(parents=True, exist_ok=True)

    # 1. Screenshot utama dual-boot HUD (Ubuntu terpilih + Windows + 4 ikon utilitas)
    bg = Image.open(OUT_DIR / "background.png").convert("RGBA")
    sel_big = Image.open(OUT_DIR / "selection_big.png").convert("RGBA")
    ubuntu_card = Image.open(ICONS_DIR / "os_ubuntu.png").convert("RGBA").resize((256, 256), Image.Resampling.LANCZOS)
    win_card = Image.open(ICONS_DIR / "os_win.png").convert("RGBA").resize((256, 256), Image.Resampling.LANCZOS)
    font_sheet = Image.open(OUT_DIR / "font.png").convert("RGBA")

    y_os = 368
    gap_os = 96
    x_left = (bg.width - (256 * 2 + gap_os)) // 2
    x_right = x_left + 256 + gap_os

    bg.alpha_composite(sel_big, (x_left - 16, y_os - 16))
    bg.alpha_composite(ubuntu_card, (x_left, y_os))
    bg.alpha_composite(win_card, (x_right, y_os))

    draw_bitmap_text_centered(bg, font_sheet, "Boot Ubuntu from EFI (ubuntu)", y_os + 286)

    tool_names = ["func_firmware.png", "tool_shell.png", "func_reset.png", "func_shutdown.png"]
    tool_size = 48
    tool_gap = 24
    tools_w = len(tool_names) * tool_size + (len(tool_names) - 1) * tool_gap
    tx_start = (bg.width - tools_w) // 2
    ty = y_os + 344
    for i, tname in enumerate(tool_names):
        timg = Image.open(ICONS_DIR / tname).convert("RGBA").resize((tool_size, tool_size), Image.Resampling.LANCZOS)
        bg.alpha_composite(timg, (tx_start + i * (tool_size + tool_gap), ty))

    bg.convert("RGB").save(SCREENSHOT_PATH, "PNG")

    # 2. Showcase grid seluruh 26 distro di repo
    cols = 7
    rows = math.ceil(len(distros) / cols)
    cell = 180
    pad = 24
    gw = cols * cell + (cols + 1) * pad
    gh = rows * cell + (rows + 1) * pad + 72
    grid_img = Image.new("RGBA", (gw, gh), BG_COLOR)

    # Glow latar halus
    amb = Image.new("RGBA", (gw, gh), (0, 0, 0, 0))
    ad = ImageDraw.Draw(amb)
    ad.ellipse((80, 40, gw // 2, gh - 40), fill=(255, 123, 0, 26))
    ad.ellipse((gw // 2, 40, gw - 80, gh - 40), fill=(0, 240, 255, 26))
    grid_img.alpha_composite(amb.filter(ImageFilter.GaussianBlur(100)))

    hdr_font = find_mono_font(22, bold=True)
    hd = ImageDraw.Draw(grid_img)
    title_txt = "CYBERPUNK HUD  //  ALL 26 REPO OS LOGOS (GLASSMORPHISM)"
    tb = hd.textbbox((0, 0), title_txt, font=hdr_font)
    hd.text(((gw - (tb[2] - tb[0])) // 2, 26), title_txt, font=hdr_font, fill=CYAN_BRIGHT)
    hd.line([(pad, 64), (gw - pad, 64)], fill=(0, 240, 255, 85), width=1)

    for idx, (distro_id, _, _) in enumerate(distros):
        r = idx // cols
        c = idx % cols
        fname = REFIND_ALIASES.get(distro_id, [f"os_{distro_id}.png"])[0]
        card = Image.open(ICONS_DIR / fname).convert("RGBA").resize((cell, cell), Image.Resampling.LANCZOS)
        px = pad + c * (cell + pad)
        py = 82 + pad + r * (cell + pad)
        grid_img.alpha_composite(card, (px, py))

    grid_img.convert("RGB").save(DISTROS_PREVIEW_PATH, "PNG")


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    ICONS_DIR.mkdir(parents=True, exist_ok=True)

    generate_background()
    generate_selection_frames()
    generate_refind_font()

    distros = parse_distros()
    for distro_id, title, accent_hex in distros:
        generate_distro_card(distro_id, title, accent_hex)

    generate_tool_icons()
    generate_preview_screenshots(distros)
    icon_count = len(list(ICONS_DIR.glob("*.png")))
    print(f"Tema Clean Futuristic Sci-Fi berhasil dibuat di: {OUT_DIR}")
    print(f"Total distro diproses: {len(distros)} | Total ikon PNG di icons/: {icon_count}")
    print(f"Screenshot preview: {SCREENSHOT_PATH} & {DISTROS_PREVIEW_PATH}")


if __name__ == "__main__":
    main()
