#!/usr/bin/env python3
"""Generate PSPalatro UI placeholder assets (Balatro-inspired dark theme).

Usage:
    python3 tools/generate_ui_assets.py                     # all assets
    python3 tools/generate_ui_assets.py --list              # list files
    python3 tools/generate_ui_assets.py --only rounded      # specific group
    python3 tools/generate_ui_assets.py --outdir /tmp/ui --orig-outdir /tmp/orig
                                                            # write nothing to the tree
"""

import os, sys, argparse, contextlib
from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = os.path.join(os.path.dirname(__file__), '..', 'assets', 'generated', 'ui')
ORIG = os.path.join(os.path.dirname(__file__), '..', 'assets', 'originals')

# ── Palette (component-library.md spec colours) ────────────────────────
# These match the reference Balatro colours from docs/design/component-library.md §2.
# Sidebar bg: #232629, Sub-box: #2A2E33, Money box: #1F2326, Score badge: #1A1A1A
# Chips pill: #0066ee, Mult pill: #ef233c, Border: #111111
DARK_PANEL    = (0x23, 0x26, 0x29, 255)   # panel bg #232629
MID_PANEL     = (0x2A, 0x2E, 0x33, 255)   # sub-box #2A2E33
LIGHT_PANEL   = (0x3A, 0x3E, 0x43, 255)   # border / highlight (derived)
HIGHLIGHT     = (0x4A, 0x4E, 0x53, 180)   # highlight (derived)
SHADOW        = (0x11, 0x16, 0x1B, 120)   # number container bg #11161B
SCORE_BADGE   = (0x1A, 0x1A, 0x1A, 255)   # score badge #1A1A1A
MONEY_BOX     = (0x1F, 0x23, 0x26, 255)   # money box #1F2326
# Legacy aliases (used by existing asset generators below)
DARK_TEAL     = DARK_PANEL
MID_TEAL      = MID_PANEL
LIGHT_TEAL    = LIGHT_PANEL
GOLD          = (224, 180, 40, 255)
WHITE         = (255, 255, 255, 255)
CARD_OUTLINE  = (0x3A, 0x3E, 0x43, 180)
CONSUMABLE_PURPLE = (75, 58, 76, 180)
# Shop panel colours (docs/design/specs/shop.md §4)
SHOP_CONTAINER_BG = (0x1F, 0x23, 0x26, 255)  # #1F2326
SHOP_CONTAINER_BORDER = (0x3E, 0x43, 0x46, 255)  # #3E4346
SHOP_RED = (0xD2, 0x23, 0x2A, 255)  # #D2232A
SHOP_GREEN = (0x00, 0xA8, 0x59, 255)  # #00A859
SHOP_PRICE_BG = (0x11, 0x11, 0x11, 255)  # #111111
SHOP_VOUCHER_PURPLE = (0xA6, 0x2B, 0x6E, 255)  # #A62B6E
SHOP_DIM_TEXT = (0x5D, 0x62, 0x65, 255)  # #5D6265


# ── Helpers ─────────────────────────────────────────────────────────────

def rounded(draw, xy, r, **kw):
    draw.rounded_rectangle(xy, radius=r, **kw)

def ensure_dir(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)

# ponytail: 2x supersample + LANCZOS downscale for AA panels/soft shadows.
# Renders at 2x canvas, draws with PIL AA primitives, applies GaussianBlur
# for soft shadow, then downscales to target size. Zero memory cost at runtime
# (baked into PNG). Kills hard edges on panel corners/bevels.
def render_aa_panel(target_w, target_h, draw_fn, shadow_blur=2.0):
    """Render a panel at 2x with AA + soft shadow, downscale to target size.
    
    draw_fn(img_2x, draw_2x) — draws the panel on the 2x canvas.
    shadow_blur — GaussianBlur radius for soft shadow (0 = no shadow).
    """
    scale = 2
    w2, h2 = target_w * scale, target_h * scale
    img = Image.new('RGBA', (w2, h2), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw_fn(img, draw)
    if shadow_blur > 0:
        img = img.filter(ImageFilter.GaussianBlur(shadow_blur))
    # LANCZOS downscale for AA (integer 1 = LANCZOS, works in all Pillow versions)
    return img.resize((target_w, target_h), 1)

# Bayer 4x4 dithering matrix for ordered dithering before quantization.
# Kills banding on gradients (editions overlay) at zero memory cost.
_BAYER_4X4 = [
    [ 0, 8, 2, 10],
    [12, 4, 14,  6],
    [ 3, 11,  1,  9],
    [15,  7, 13,  5],
]

def _dither_ch(ch, px, py):
    """Dither a single channel value using Bayer 4x4."""
    dithered = ch + (_BAYER_4X4[py & 3][px & 3] - 8)
    return max(0, min(255, dithered))

def apply_bayer_dithering(img):
    """Apply Bayer 4x4 ordered dithering to an RGBA image in-place."""
    pixels = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            pixels[x, y] = (_dither_ch(r, x, y), _dither_ch(g, x, y), _dither_ch(b, x, y), a)
    return img

# ── Generators ──────────────────────────────────────────────────────────

def gen_rounded_rect(outdir):
    """32x32 rounded panel background (9-slice corner) — AA + soft shadow."""
    path = os.path.join(ORIG, 'rounded_rect.png')
    def draw_fn(img, d):
        rounded(d, [0,0,img.width-1,img.height-1], 12, fill=DARK_TEAL)
        rounded(d, [0,0,img.width-1,img.height-1], 12, outline=LIGHT_TEAL, width=2)
        rounded(d, [2,2,img.width-3,16], 10, fill=HIGHLIGHT)
    img = render_aa_panel(32, 32, draw_fn, shadow_blur=1.5)
    img.save(path)
    print(f"  {path}")
    return path

def gen_rounded_rect_border(outdir):
    """32x32 border with solid fill — AA + soft shadow."""
    path = os.path.join(ORIG, 'rounded_rect_border.png')
    def draw_fn(img, d):
        d.rectangle([0,0,img.width-1,img.height-1], fill=DARK_TEAL)
        rounded(d, [0,0,img.width-1,img.height-1], 12, outline=LIGHT_TEAL, width=2)
        rounded(d, [4,4,img.width-5,img.height-5], 8, outline=LIGHT_TEAL, width=2)
    img = render_aa_panel(32, 32, draw_fn, shadow_blur=1.5)
    img.save(path)
    print(f"  {path}")
    return path

def gen_shop_inner(outdir):
    """234x150 shop panel background (fully opaque) — AA + soft shadow."""
    path = os.path.join(ORIG, 'shop_inner_234x150.png')
    w, h = 234, 150
    def draw_fn(img, d):
        w2, h2 = img.width, img.height
        d.rectangle([0,0,w2-1,h2-1], fill=SHOP_CONTAINER_BG)
        d.rectangle([0,0,w2-1,h2-1], outline=SHOP_CONTAINER_BORDER, width=2)
        d.rectangle([4,4,w2-5,h2-5], outline=HIGHLIGHT, width=2)
        # solid highlight (was semi-transparent)
        d.line([(8,6),(w2-9,6)], fill=LIGHT_TEAL, width=2)
        d.line([(8,8),(w2-9,8)], fill=MID_TEAL, width=2)
        # solid shadow
        d.line([(8,h2-8),(w2-9,h2-8)], fill=SHADOW, width=2)
        d.line([(8,h2-10),(w2-9,h2-10)], fill=DARK_PANEL, width=2)
    img = render_aa_panel(w, h, draw_fn, shadow_blur=2.0)
    img.save(path)
    print(f"  {path}")
    return path

def gen_shop_bg_pattern(outdir):
    """64x64 marble pattern overlay (tiled, low alpha)."""
    path = os.path.join(ORIG, 'shop_bg_pattern.png')
    w, h = 64, 64
    img = Image.new('RGBA', (w, h), (0,0,0,0))
    # Create a subtle diagonal cross-hatch
    for y in range(h):
        for x in range(w):
            # diagonal pattern every 8px
            if (x + y) % 8 == 0 or (x - y + 64) % 8 == 0:
                alpha = 15 if (x % 2 == 0) else 25
                img.putpixel((x,y), (35,35,35,alpha))
            elif (x % 8 == 0 or y % 8 == 0):
                img.putpixel((x,y), (25,25,25,40))
    # Apply blur for a soft pattern
    img = img.filter(ImageFilter.GaussianBlur(1.0))
    img.save(path)
    print(f"  {path}")
    return path

def gen_slot_empty(outdir):
    """136x184 spritesheet (4x4) of empty card outlines with solid fill — AA + soft shadow."""
    bg_fill = SHOP_CONTAINER_BG
    # Regular card slot
    path = os.path.join(outdir, 'shop', 'slot_empty_34x46.png')
    ensure_dir(path)
    def draw_fn(img, d):
        for row in range(4):
            for col in range(4):
                x, y = col*34*2, row*46*2
                d.rectangle([x+2,y+2,x+64,y+88], fill=bg_fill)
                rounded(d, [x+2,y+2,x+64,y+88], 6, outline=SHOP_CONTAINER_BORDER, width=2)
                rounded(d, [x+4,y+4,x+62,y+86], 4, outline=SHOP_CONTAINER_BORDER, width=2)
    img = render_aa_panel(136, 184, draw_fn, shadow_blur=1.0)
    img.save(path)
    print(f"  {path}")
    
    # Consumable variant (purple tint)
    bg2 = (28, 22, 28, 255)
    path2 = os.path.join(outdir, 'shop', 'slot_empty_34x46_consumable.png')
    ensure_dir(path2)
    def draw_fn2(img, d):
        for row in range(4):
            for col in range(4):
                x, y = col*34*2, row*46*2
                d.rectangle([x+2,y+2,x+64,y+88], fill=bg2)
                rounded(d, [x+2,y+2,x+64,y+88], 6, outline=CONSUMABLE_PURPLE, width=2)
                rounded(d, [x+4,y+4,x+62,y+86], 4, outline=CONSUMABLE_PURPLE, width=2)
    img2 = render_aa_panel(136, 184, draw_fn2, shadow_blur=1.0)
    img2.save(path2)
    print(f"  {path2}")

def gen_editions(outdir):
    """512x256 edition stickers atlas (foil, holo, poly, negative) — pre-dithered."""
    path = os.path.join(ORIG, 'editions.png')
    w, h = 512, 256
    img = Image.new('RGBA', (w, h), (0,0,0,0))
    editions = [
        ('foil', (180, 200, 255)),
        ('holo', (255, 200, 255)),
        ('polychrome', (255, 220, 100)),
        ('negative', (150, 100, 200)),
    ]
    d = ImageDraw.Draw(img)
    cell_w, cell_h = 128, 256
    for i, (name, color) in enumerate(editions):
        x = i * cell_w
        # gradient
        for py in range(cell_h):
            t = py / cell_h
            r = int(color[0] * (1-t) + 80 * t)
            g = int(color[1] * (1-t) + 80 * t)
            b = int(color[2] * (1-t) + 100 * t)
            d.line([(x,py),(x+cell_w-1,py)], fill=(r,g,b,255))
        d.rectangle([x,0,x+cell_w-1,cell_h-1], outline=(255,255,255,255), width=1)
    # ponytail: pre-dither the gradient to kill banding when quantized to 4444.
    # Pairs with #845's runtime Bayer dithering — double protection.
    apply_bayer_dithering(img)
    img.save(path)
    print(f"  {path}")

def gen_full_render(outdir):
    """_full_render.png — reference composite (480x272)."""
    path = os.path.join(outdir, '_full_render.png')
    ensure_dir(path)
    w, h = 480, 272
    img = Image.new('RGBA', (w, h), SHOP_CONTAINER_BG)
    # Sidebar area
    d = ImageDraw.Draw(img)
    d.rectangle([0,0,118,h-1], fill=DARK_PANEL)
    d.line([(118,0),(118,h-1)], fill=SHOP_CONTAINER_BORDER, width=1)
    # Shop panel area
    d.rectangle([135,124,368,273], fill=SHOP_CONTAINER_BG)
    d.rectangle([135,124,368,273], outline=SHOP_CONTAINER_BORDER, width=1)
    # Card slots
    for i, cx in enumerate([145, 185, 225, 265]):
        d.rectangle([cx,190,cx+34,236], fill=(0,0,0,100))
        d.rectangle([cx,190,cx+34,236], outline=CARD_OUTLINE, width=1)
    img.save(path)
    print(f"  {path}")

# ── Main ────────────────────────────────────────────────────────────────

GROUPS = {
    'rounded':     [gen_rounded_rect, gen_rounded_rect_border],
    'shop':        [gen_shop_inner, gen_shop_bg_pattern],
    'editions':    [gen_editions],
    'full':        [],
    'all':         [gen_rounded_rect, gen_rounded_rect_border,
                    gen_shop_inner, gen_shop_bg_pattern,
                    gen_editions],
}

def main():
    global ORIG  # rebound below for --orig-outdir; declared here because argparse reads it
    parser = argparse.ArgumentParser(description='Generate PSPalatro UI assets')
    parser.add_argument('--outdir', default=OUT, help='Output directory')
    parser.add_argument('--orig-outdir', default=ORIG,
                        help='Output directory for the four generators that write into '
                             'assets/originals/ regardless of --outdir (#1428: passing both lets '
                             'tools/check_ui_asset_drift.py regenerate without touching the tree)')
    parser.add_argument('--list', action='store_true', help='List all generated files')
    parser.add_argument('--list-outputs', action='store_true',
                        help='Print the paths this generator writes, one per line, relative to '
                             'the repository root (writes nothing)')
    parser.add_argument('--only', choices=list(GROUPS.keys()) + ['all'],
                       default='all', help='Group to generate')
    args = parser.parse_args()

    outdir = os.path.abspath(args.outdir)

    if args.list_outputs:
        # #1328: the Makefile declares these paths as build targets, so the list has
        # to come from the generator itself — a hand-maintained list in the Makefile
        # silently loses an output the day a generator is added or renamed.
        # Implemented by capturing save() calls: the generators write to a mix of
        # --outdir and ORIG, so dry-running them is the only honest way to learn
        # both. (Image.save is the one call every generator ends with.)
        root = os.path.abspath(os.path.join(os.path.dirname(__file__), os.pardir))
        saved = []
        real_save = Image.Image.save

        def _record(self, fp, *a, **kw):
            saved.append(os.path.abspath(fp))

        Image.Image.save = _record
        try:
            # The generators print each path they write; that chatter must not
            # reach stdout, which make parses as the target list.
            with contextlib.redirect_stdout(sys.stderr):
                for fn in GROUPS['all']:
                    fn(outdir)
        finally:
            Image.Image.save = real_save
        for p in sorted(set(saved)):
            print(os.path.relpath(p, root))
        return

    if args.list:
        paths = []
        for fns in GROUPS.values():
            for fn in fns:
                paths.append(fn.__doc__ or "?")
        for p in sorted(set(paths)):
            print(f"  {p}")
        return

    # #1428: four generators write to the module-level ORIG (assets/originals/)
    # rather than to the `outdir` they are passed, so redirecting --outdir alone
    # still writes into the tree. Rebinding after the --list branches have
    # returned (--list-outputs has to keep reporting the committed paths) makes
    # `--outdir X --orig-outdir Y` a complete redirect, which is what
    # tools/check_ui_asset_drift.py needs to compare without dirtying the tree.
    ORIG = os.path.abspath(args.orig_outdir)

    for fn in GROUPS[args.only]:
        fn(outdir)
    
    print(f"\nDone. Assets regenerated in {outdir}")
    print("Run `make deploy-ppsspp` to copy them to PPSSPP.")

if __name__ == '__main__':
    main()
