"""Build market atlases from market_icons.png. Regenerate it with node tools/market_icons.cjs."""
import argparse
import hashlib
import io
import json
from pathlib import Path

from PIL import Image, ImageColor, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ART = Path(__file__).resolve().parent / "lucide"
SLOTS = json.loads((ART / "manifest.json").read_text(encoding="utf-8"))["icons"]
SIZE = 32
PALETTE = {
    "background": "#111315", "panel": "#191C1F", "card": "#22262A",
    "hover": "#30353A", "border": "#3D4349", "primary": "#F0F1F2",
    "secondary": "#A3ABB4", "accent": "#D5A15D", "sell_all": "#2867B2",
}
SURFACES = {
    "normal": (PALETTE["border"], PALETTE["card"]), "hover": ("#58616A", PALETTE["hover"]),
    "active": (PALETTE["accent"], "#42464A"), "disabled": ("#2E3236", "#202326"),
    "panel": (PALETTE["border"], PALETTE["panel"]),
    "primary": (PALETTE["accent"], "#303438"),
}
# Only the hover edge brightens. White labels stay on the AA base.
def trade_colors(base, hover, pressed, disabled):
    return {"normal": (base, base), "hover": (hover, base),
            "active": (pressed, pressed), "disabled": (disabled, disabled),
            "focus": ("#FFFFFF", base)}


BULK = trade_colors("#2867B2", "#3478C9", "#204D84", "#293D54")
BUY = trade_colors("#287A4D", "#30905B", "#1D5B39", "#263F35")
SELL = trade_colors("#B44040", "#CC5050", "#883131", "#503236")


def verify_svg(path, expected):
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f"Vendor source differs from manifest: {path.name}")


def render_sources():
    # Optional author dependency. Ordinary runtime atlas rebuilds use the committed PNGs.
    import resvg_py
    manifest = json.loads((ART / "manifest.json").read_text(encoding="utf-8"))
    for name in sorted(set(SLOTS.values())):
        svg = ART / "svg" / f"{name}.svg"
        verify_svg(svg, manifest["sha256"][svg.name])
        data = svg.read_text(encoding="utf-8").replace('stroke="currentColor"', 'stroke="#F0F1F2"')
        raw = Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_string=data, width=512, height=512))).convert("RGBA")
        mask = raw.getchannel("A")
        bounds = mask.getbbox()
        if not bounds:
            raise ValueError(f"Empty SVG: {name}")
        # Shared 24x24 drawing grid / 2-unit stroke. Optical placement is translated,
        # not independently rescaled: small marks and taller silhouettes keep equal strokes.
        x, y, xx, yy = bounds
        dx = round(max(-20, min(20, (512-x-xx)/2)))
        dy = round(max(-20, min(20, (512-y-yy)/2)))
        grid = Image.new("L", (576, 576))
        grid.paste(mask, (32+dx, 32+dy))
        for target in (128, 256):
            path = ART / "png" / str(target) / (name+".png")
            path.parent.mkdir(parents=True, exist_ok=True)
            rgba = Image.new("RGBA", (target, target), ImageColor.getrgb(PALETTE["primary"])+(255,))
            rgba.putalpha(grid.resize(rgba.size, Image.Resampling.LANCZOS))
            rgba.save(path, format="PNG", optimize=False, compress_level=9)


def rasterize(multiplier):
    texture = Image.new("RGBA", (256*multiplier, 256*multiplier), (255,255,255,0))
    sheet = Image.open(ROOT / "tools" / "market_icons.png").getchannel("A")
    step = SIZE * multiplier
    for index in range(len(SLOTS)):
        x, y = index % 8 * 128, index // 8 * 128
        mask = sheet.crop((x, y, x+128, y+128)).resize((step, step), Image.Resampling.LANCZOS)
        cell = Image.new("RGBA", (step,step), (255,255,255,0))
        cell.putalpha(mask)
        texture.paste(cell, (index%8*step,index//8*step))
    brush = ImageDraw.Draw(texture)
    def tile(x, y, w, h, col):
        d = multiplier
        brush.rectangle((x*d,y*d,(x+w)*d-1,(y+h)*d-1),fill=ImageColor.getrgb(col)+(255,))
    tile(228,228,8,8,PALETTE["hover"])
    tile(244,228,8,8,PALETTE["secondary"])
    # Padlock in the first unused slot after the market glyphs.
    d = multiplier
    brush.arc((42*d,165*d,54*d,181*d),180,360,fill="white",width=3*d)
    brush.rounded_rectangle((38*d,173*d,58*d,188*d),radius=3*d,outline="white",width=3*d)
    brush.line((48*d,179*d,48*d,183*d),fill="white",width=2*d)
    tiles={}
    for prefix,offset,group in [("buy_",4,BUY),("sell_",100,SELL)]:
        for i,(state,pair) in enumerate(group.items()):
            for row,(kind,col) in enumerate(zip(("edge","fill"),pair)):
                x,y=offset+i*16,200+row*8
                tile(x,y,4,4,col)
                tiles[f"{kind}_{prefix}{state}"]=(x+1,y+1)
    for prefix, offset, group in [("",164,SURFACES),("bulk_",4,BULK)]:
        for i,(state,pair) in enumerate(group.items()):
            for row,(kind,col) in enumerate(zip(("edge","fill"),pair)):
                x,y=offset+i*16,240+row*8
                tile(x,y,4,4,col)
                tiles[f"{kind}_{prefix}{state}"]=(x+1,y+1)
    for i,(key,col) in enumerate(PALETTE.items()):
        x,y=4+i*12,224
        tile(x,y,4,4,col); tiles["base_"+key]=(x+1,y+1)
    return texture, tiles


def atlas(path):
    lines=['ImageSetClass {',' Name "ddm_icons"',' RefSize 256 256',' Textures {']
    for multiplier,suffix in [(1,""),(2,"@2x")]:
        texture,tiles=rasterize(multiplier)
        name=f"ddm_icons{suffix}.edds"
        # The pixel format equals vanilla dayz_additional_gui.edds (BGRA8, 32 bpp).
        # Lossless RGBA preserves the palette exactly and costs only 1.25 MiB total.
        texture.save(path/name,format="DDS")
        lines.extend(['  ImageSetTextureClass {',f'   mpix {multiplier}',f'   path "DDM_Market/gui/{name}"','  }'])
    lines.extend([' }',' Images {'])
    regions=[(name,i%8*SIZE,i//8*SIZE,SIZE) for i,name in enumerate(SLOTS)]
    regions.extend([('lock',32,160,32),('selection',228,228,8),('scroll',244,228,8)])
    regions.extend((name,x,y,1) for name,(x,y) in tiles.items())
    for n,x,y,w in regions:
        lines += [f'  ImageSetDefClass {n} {{',f'   Name "{n}"',f'   Pos {x} {y}',f'   Size {w} {w}','   Flags 0','  }']
    lines.extend([' }','}'])
    (path/"ddm_icons.imageset").write_bytes(("\n".join(lines)+"\n").encode("ascii"))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--render-sources",action="store_true",help="regenerate the 128px and 256px PNGs from verified original SVGs")
    args=parser.parse_args()
    if args.render_sources: render_sources()
    atlas(ROOT/"DDM_Market"/"gui")
