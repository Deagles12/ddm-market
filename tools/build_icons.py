"""Build transparent DDM Market atlases from vendored Lucide vectors. No network calls."""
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
    "background": "#141618", "panel": "#1C1F22", "card": "#25292D",
    "hover": "#34393E", "border": "#3D4349", "primary": "#E8EAED",
    "secondary": "#939BA4", "accent": "#D5A15D", "sell_all": "#3478C9",
}
SURFACES = {
    "normal": (PALETTE["border"], PALETTE["card"]), "hover": ("#58616A", PALETTE["hover"]),
    "active": (PALETTE["accent"], "#42464A"), "disabled": ("#2E3236", "#202326"),
    "panel": (PALETTE["border"], PALETTE["panel"]),
    "primary": (PALETTE["accent"], "#303438"),
}
BULK = {
    "normal": ("#5592D8", PALETTE["sell_all"]), "hover": ("#79AEE6", "#4387D7"),
    "active": ("#91C0EA", "#285D99"), "disabled": ("#3D4957", "#29343F"),
}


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
        data = svg.read_text(encoding="utf-8").replace('stroke="currentColor"', 'stroke="#E8EAED"')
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
    for index, asset in enumerate(SLOTS.values()):
        # Use neutral white RGB beneath alpha; DayZ ImageWidget.SetColor is the final tint.
        path = ART / "png" / "256" / (asset+".png")
        with Image.open(path) as source:
            step = SIZE*multiplier
            mask = source.getchannel("A").resize((step,step), Image.Resampling.LANCZOS)
        cell = Image.new("RGBA", (step,step), (255,255,255,0))
        cell.putalpha(mask)
        texture.paste(cell, (index%8*step,index//8*step))
    brush = ImageDraw.Draw(texture)
    def tile(x, y, w, h, col):
        d = multiplier
        brush.rectangle((x*d,y*d,(x+w)*d-1,(y+h)*d-1),fill=ImageColor.getrgb(col)+(255,))
    tile(228,228,8,8,PALETTE["hover"])
    tile(244,228,8,8,PALETTE["secondary"])
    tiles={}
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
    regions.extend([('selection',228,228,8),('scroll',244,228,8)])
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
