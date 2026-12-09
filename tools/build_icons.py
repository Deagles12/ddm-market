"""Rebuild the native DayZ mpix 1x/2x atlases from optically aligned HUD glyphs."""
from pathlib import Path
from PIL import Image, ImageDraw

ICONS = {
    "search": ["c 10 10 6", "l 15 15 21 21"],
    "filter": ["l 3 5 21 5 14 13 14 20 10 18 10 13 3 5"],
    "sort": ["l 3 5 13 5", "l 3 11 10 11", "l 3 17 7 17", "l 17 4 17 20", "l 13 16 17 20 21 16"],
    "heart": ["l 12 20 4 12 3 8 5 5 8 5 12 8 16 5 19 5 21 8 20 12 12 20"],
    "cart": ["l 2 4 5 4 8 15 18 15 21 7 6 7", "c 9 20 1", "c 17 20 1"],
    "settings": ["l 3 7 8 7", "c 11 7 3", "l 14 7 21 7", "l 3 17 13 17", "c 16 17 3", "l 19 17 21 17"],
    "refresh": ["a 12 12 8 42 312", "l 18 3 19 8 14 8"],
    "plus": ["l 12 5 12 19", "l 5 12 19 12"],
    "trash": ["l 4 6 20 6", "l 8 6 8 3 16 3 16 6", "l 6 6 7 21 17 21 18 6", "l 10 10 10 17", "l 14 10 14 17"],
    "ammo": ["l 4 20 4 9 7 4 10 9 10 20 4 20", "l 4 16 10 16", "l 14 20 14 9 17 4 20 9 20 20 14 20", "l 14 16 20 16"],
    "shield": ["l 12 3 20 6 20 12 17 17 12 21 7 17 4 12 4 6 12 3", "l 9 12 11 14 15 10"],
    "grid": ["r 4 4 10 10", "r 14 4 20 10", "r 4 14 10 20", "r 14 14 20 20"],
    "weight": ["c 12 6 3", "l 8 9 16 9 20 20 4 20 8 9"],
    "stack": ["l 3 9 12 4 21 9 12 14 3 9", "l 3 13 12 18 21 13", "l 3 17 12 22 21 17"],
    "stock": ["l 3 21 3 9 12 3 21 9 21 21 3 21", "r 7 11 17 21", "l 7 15 17 15", "l 7 18 17 18"],
    "caliber": ["c 12 12 8", "c 12 12 3", "l 12 2 12 5", "l 12 19 12 22", "l 2 12 5 12", "l 19 12 22 12"],
    "cargo": ["r 4 7 20 21", "r 3 4 21 8", "l 9 12 15 12"],
    "liquid": ["l 12 3 17 10 19 14 18 18 15 21 9 21 6 18 5 14 7 10 12 3", "l 8 16 10 18"],
    "coins": ["c 12 12 8", "l 15 9 10 9 9 10 10 12 14 12 15 14 14 15 9 15", "l 12 7 12 17"],
    "yield": ["r 4 4 20 20", "l 7 15 11 11 14 14 17 8", "l 14 8 17 8 17 11"],
    "demand": ["l 4 19 4 15", "l 9 19 9 12", "l 14 19 14 8", "l 19 19 19 4"],
    "up": ["l 4 17 10 11 14 15 20 7", "l 15 7 20 7 20 12"],
    "down": ["l 4 7 10 13 14 9 20 17", "l 15 17 20 17 20 12"],
    "minus": ["l 5 12 19 12"],
    "left": ["l 15 5 8 12 15 19"],
    "right": ["l 9 5 16 12 9 19"],
    "close": ["l 5 5 19 19", "l 5 19 19 5"],
    "preview": ["l 12 3 20 7 20 17 12 21 4 17 4 7 12 3", "l 4 7 12 12 20 7", "l 12 12 12 21"],
    "check": ["l 4 12 9 17 20 6"],
}
ICONS.update({'brand': ['l 2 20 9 9 14 17 9 17', 'l 9 8 13 2 22 17 17 17', 'l 2 20 20 20'], 'bag': ['l 9 6 9 4 15 4 15 6', 'l 6 8 8 6 16 6 18 8 20 18 18 21 6 21 4 18 6 8', 'r 8 13 16 18', 'l 7 10 17 10'], 'star': ['l 12 2 15 9 22 9 17 14 19 21 12 17 5 21 7 14 2 9 9 9 12 2'], 'orders': ['l 5 3 16 3 20 7 20 21 5 21 5 3', 'l 15 4 15 8 19 8', 'l 8 12 16 12', 'l 8 16 14 16'], 'chart': ['l 3 20 3 17', 'l 8 20 8 15', 'l 13 20 13 11', 'l 18 20 18 7', 'l 3 13 10 9 13 10 20 3', 'l 16 3 20 3 20 7'], 'location': ['c 12 9 3', 'l 12 22 5 12 4 8 6 4 9 2 15 2 18 4 20 8 19 12 12 22'], 'medical': ['r 3 7 21 20', 'l 8 7 8 4 16 4 16 7', 'l 12 10 12 17', 'l 8 13 16 13'], 'food': ['l 3 13 21 13 18 19 15 21 9 21 6 19 3 13', 'l 8 10 9 8 7 5 8 3', 'l 13 10 14 8 12 5 13 2', 'l 18 10 19 8 17 5 18 3'], 'clothing': ['l 8 3 4 5 1 10 5 13 7 10 7 21 17 21 17 10 19 13 23 10 20 5 16 3 14 6 10 6 8 3'], 'gear': ['l 3 16 3 13 5 8 9 5 15 5 19 8 21 13 21 16 3 16', 'l 6 17 7 19 9 19', 'l 17 17 16 19 14 19'], 'tool': ['l 3 21 2 19 11 10 10 6 13 3 15 2 14 6 17 8 21 5 21 8 17 12 14 12 5 21 3 21'], 'credit': ['r 2 5 22 20', 'l 3 10 21 10', 'l 6 16 10 16']})
SIZE = 32
SCALE = 8
INK = (241, 239, 227)  # Same RGB beneath transparent pixels prevents a black bilinear fringe.
SURFACES = {
    "normal": ((67, 65, 51), (37, 38, 32)),
    "hover": ((132, 124, 97), (60, 61, 48)),
    "active": ((246, 185, 99), (156, 103, 48)),
    "disabled": ((47, 49, 42), (31, 34, 28)),
    "panel": ((65, 62, 48), (26, 27, 23)),
    "primary": ((203, 148, 75), (112, 77, 41)),
}


def rasterize(multiplier):
    texture = Image.new("RGBA", (256 * multiplier, 256 * multiplier), (*INK, 0))
    for index, (name, commands) in enumerate(ICONS.items()):
        cell = Image.new("L", (SIZE*SCALE, SIZE*SCALE))
        draw = ImageDraw.Draw(cell)
        shade = 255
        for command in commands:
            symbol, *values = command.split()
            values = [int(v) for v in values]
            if symbol == "l":
                points = [((x+4)*SCALE,(y+4)*SCALE) for x,y in zip(values[::2],values[1::2])]
                draw.line(points,fill=shade,width=2*SCALE,joint="curve")
                for x,y in points:
                    draw.ellipse((x-SCALE,y-SCALE,x+SCALE,y+SCALE),fill=shade)
            elif symbol == "r":
                draw.rectangle(tuple((v+4)*SCALE for v in values),outline=shade,width=2*SCALE)
            else:
                x,y,r,*angles = values
                box = tuple((v+4)*SCALE for v in (x-r,y-r,x+r,y+r))
                if symbol == "a":
                    draw.arc(box,*angles,fill=shade,width=2*SCALE)
                else:
                    draw.ellipse(box,outline=shade,width=2*SCALE)
        step = SIZE * multiplier
        ink = Image.new("RGBA", (step, step), (*INK, 255))
        ink.putalpha(cell.resize((step, step), Image.Resampling.LANCZOS))
        texture.paste(ink, (index % 8 * step, index // 8 * step))
    swatch = ImageDraw.Draw(texture)
    def tile(x, y, w, h, rgb):
        d = multiplier
        swatch.rectangle((x*d, y*d, (x+w)*d-1, (y+h)*d-1), fill=(*rgb, 255))
    tile(228, 228, 8, 8, (81, 75, 57))
    tile(244, 228, 8, 8, (108, 103, 83))
    tiles = {}
    for index, (state, colors) in enumerate(SURFACES.items()):
        for row, (prefix, rgb) in enumerate(zip(("edge", "fill"), colors)):
            x, y = 164 + index * 16, 240 + row * 8
            tile(x, y, 4, 4, rgb)
            tiles[f"{prefix}_{state}"] = (x + 1, y + 1)
    return texture, tiles


def atlas(path):
    # Vanilla DayZ xbox_buttons.imageset uses this same 1x / 2x density scheme.
    lines = ['ImageSetClass {',' Name "ddm_icons"',' RefSize 256 256',' Textures {']
    for multiplier, suffix in ((1, ""), (2, "@2x")):
        texture, tiles = rasterize(multiplier)
        filename = f"ddm_icons{suffix}.edds"
        texture.save(path/filename, format="DDS", pixel_format="DXT5")
        lines.extend(['  ImageSetTextureClass {', f'   mpix {multiplier}',
                      f'   path "DDM_Market/gui/{filename}"', '  }'])
    lines.extend([' }',' Images {'])
    for i,name in enumerate(ICONS):
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {i%8*SIZE} {i//8*SIZE}',f'   Size {SIZE} {SIZE}','   Flags 0','  }']
    for name,x in (("selection",228),("scroll",244)):
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {x} 228','   Size 8 8','   Flags 0','  }']
    for name, (x, y) in tiles.items():
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {x} {y}','   Size 1 1','   Flags 0','  }']
    lines += [' }','}']
    (path/"ddm_icons.imageset").write_text("\n".join(lines)+"\n",encoding="ascii")


if __name__ == "__main__":
    atlas(Path(__file__).resolve().parents[1]/"DDM_Market"/"gui")
