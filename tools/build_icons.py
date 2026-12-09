"""Rebuild the 256x128 DDM HUD atlas from original, uniform 24-unit glyphs."""
from pathlib import Path
from PIL import Image, ImageDraw

ICONS = {
    "search": ["c 10 10 6", "l 15 15 21 21"],
    "filter": ["l 3 5 21 5 14 13 14 20 10 18 10 13 3 5"],
    "sort": ["l 4 6 15 6", "l 4 11 12 11", "l 4 16 10 16", "l 18 7 18 20", "l 15 17 18 20 21 17"],
    "heart": ["l 12 20 4 12 3 8 5 5 8 5 12 8 16 5 19 5 21 8 20 12 12 20"],
    "cart": ["l 2 4 5 4 8 15 18 15 21 7 6 7", "c 9 20 1", "c 17 20 1"],
    "settings": ["c 12 12 3", "l 10 3 14 3 15 6 18 7 21 9 20 12 21 15 18 17 15 18 14 21 10 21 9 18 6 17 3 15 4 12 3 9 6 7 9 6 10 3"],
    "refresh": ["a 12 12 8 18 294", "l 19 4 20 9 15 8", "l 4 20 4 15 9 16"],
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
SIZE = 32
SCALE = 4
COLORS = {"heart": (232,181,122,255), "ammo": (232,181,122,255)}
SURFACES = {
    "normal": ((64, 67, 55), (41, 44, 36)),
    "hover": ((132, 124, 97), (60, 61, 48)),
    "active": ((211, 155, 94), (130, 89, 48)),
    "disabled": ((47, 49, 42), (31, 34, 28)),
    "panel": ((71, 73, 60), (27, 30, 24)),
    "primary": ((175, 119, 66), (103, 66, 36)),
}


def atlas(path):
    texture = Image.new("RGBA", (256,128))
    for index, (name, commands) in enumerate(ICONS.items()):
        cell = Image.new("RGBA", (SIZE*SCALE, SIZE*SCALE))
        draw = ImageDraw.Draw(cell)
        shade = COLORS.get(name,(242,242,242,255))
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
        texture.paste(cell.resize((SIZE,SIZE),Image.Resampling.LANCZOS), (index%8*SIZE,index//8*SIZE))
    swatch = ImageDraw.Draw(texture)
    swatch.rectangle((228,100,235,107), fill=(81,75,57,255))
    swatch.rectangle((244,100,251,107), fill=(108,103,83,255))
    tiles = {}
    for index, (state, colors) in enumerate(SURFACES.items()):
        for row, (prefix, rgb) in enumerate(zip(("edge", "fill"), colors)):
            x, y = 164 + index * 16, 112 + row * 8
            swatch.rectangle((x, y, x + 3, y + 3), fill=(*rgb, 255))
            tiles[f"{prefix}_{state}"] = (x + 1, y + 1)
    texture.save(path/"ddm_icons.edds",format="DDS",pixel_format="DXT5")
    lines = ['ImageSetClass {',' Name "ddm_icons"',' RefSize 256 128',' Textures {','  ImageSetTextureClass {','   mpix 1','   path "DDM_Market/gui/ddm_icons.edds"','  }',' }',' Images {']
    for i,name in enumerate(ICONS):
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {i%8*SIZE} {i//8*SIZE}',f'   Size {SIZE} {SIZE}','   Flags 0','  }']
    for name,x in (("selection",228),("scroll",244)):
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {x} 100','   Size 8 8','   Flags 0','  }']
    for name, (x, y) in tiles.items():
        lines += [f'  ImageSetDefClass {name} {{',f'   Name "{name}"',f'   Pos {x} {y}','   Size 1 1','   Flags 0','  }']
    lines += [' }','}']
    (path/"ddm_icons.imageset").write_text("\n".join(lines)+"\n",encoding="ascii")


if __name__ == "__main__":
    atlas(Path(__file__).resolve().parents[1]/"DDM_Market"/"gui")
