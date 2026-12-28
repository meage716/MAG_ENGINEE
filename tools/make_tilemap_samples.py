# Tilemap iceri alma ornekleri (Asama 25.3b): examples/tilemaps/ altina tileset gorseli, Tiled haritasi (.tmx + harici
# .tsx; katmanlar csv, base64 ve base64+zlib) ve LDtk projesi (.ldtk) yazar. Tests/tilemap_import_tests.c bunlari iceri alir.
#   python tools/make_tilemap_samples.py
import base64, json, os, struct, zlib

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'examples', 'tilemaps')
W, H, CELL = 20, 12, 16
# Hucreler: 0 zemin, 1 duvar (gecilmez), 2 cim (zemin grass), 3 su (tetik water, 3 -> 5 canli), 4 gizlenme, 5 su ikinci kare,
# 6 merdiven, 7 cati, 8 uzak arka plan.
COLORS = [(64, 72, 80), (192, 48, 48), (48, 160, 64), (48, 80, 208), (128, 64, 144), (96, 144, 240), (140, 100, 60), (224, 192, 48),
          (30, 34, 60), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)]


def png(path, width, height, pixel):
    rows = b''.join(b'\x00' + b''.join(bytes(pixel(x, y)) for x in range(width)) for y in range(height))
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xFFFFFFFF)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


def tile_pixel(x, y):
    t = (y // CELL) * 8 + x // CELL
    r, g, b = COLORS[t]
    edge = x % CELL == 0 or y % CELL == 0
    return (max(r - 20, 0), max(g - 20, 0), max(b - 20, 0), 255) if edge else (r, g, b, 255)


def ground():
    cells = []
    for r in range(H):
        for c in range(W):
            t = 0
            if c == 10:
                t = 1
            elif c == 6 and 6 <= r <= 8:
                t = 2
            elif c == 8 and 6 <= r <= 8:
                t = 3
            elif c == 5 and 6 <= r <= 8:
                t = 4
            elif c == 3 and 2 <= r <= 9:
                t = 6
            cells.append(t)
    return cells


def roof():
    return [7 if (r == 2 and c == 12) else -1 for r in range(H) for c in range(W)]


def tiled():
    gids = lambda cells: [0 if t < 0 else t + 1 for t in cells]
    csv = ',\n'.join(','.join(str(g) for g in gids(ground())[r * W:(r + 1) * W]) for r in range(H))
    raw_roof = b''.join(struct.pack('<I', g) for g in gids(roof()))
    raw_back = b''.join(struct.pack('<I', 9) for _ in range(W * H))
    tmx = f'''<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" tiledversion="1.10.2" orientation="orthogonal" renderorder="right-down" width="{W}" height="{H}" tilewidth="{CELL}" tileheight="{CELL}" infinite="0" nextlayerid="4" nextobjectid="1">
 <tileset firstgid="1" source="dungeon.tsx"/>
 <layer id="3" name="Far Back" width="{W}" height="{H}" parallaxx="0.5" parallaxy="0.5">
  <data encoding="base64" compression="zlib">{base64.b64encode(zlib.compress(raw_back)).decode()}</data>
 </layer>
 <layer id="1" name="Ground" width="{W}" height="{H}">
  <data encoding="csv">
{csv}
</data>
 </layer>
 <layer id="2" name="Roof" width="{W}" height="{H}">
  <properties>
   <property name="above" type="bool" value="true"/>
  </properties>
  <data encoding="base64">{base64.b64encode(raw_roof).decode()}</data>
 </layer>
</map>
'''
    tsx = f'''<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.10.2" name="dungeon" tilewidth="{CELL}" tileheight="{CELL}" tilecount="16" columns="8">
 <image source="dungeon_tiles.png" width="{8 * CELL}" height="{2 * CELL}"/>
 <tile id="1"><properties><property name="solid" type="bool" value="true"/></properties></tile>
 <tile id="2"><properties><property name="floor" value="grass"/></properties></tile>
 <tile id="3">
  <properties><property name="trigger" value="water"/></properties>
  <animation><frame tileid="3" duration="200"/><frame tileid="5" duration="200"/></animation>
 </tile>
 <tile id="4"><properties><property name="hide" type="bool" value="true"/></properties></tile>
 <tile id="6"><properties><property name="ladder" type="bool" value="true"/></properties></tile>
</tileset>
'''
    open(os.path.join(ROOT, 'dungeon.tmx'), 'w', encoding='utf-8', newline='\n').write(tmx)
    open(os.path.join(ROOT, 'dungeon.tsx'), 'w', encoding='utf-8', newline='\n').write(tsx)


def ldtk():
    def tiles(cells):
        return [{"px": [(i % W) * CELL, (i // W) * CELL], "src": [(t % 8) * CELL, (t // 8) * CELL], "f": 0, "t": t, "d": [i]} for i, t in enumerate(cells) if t >= 0]
    collision = [1 if c == 15 else 0 for r in range(H) for c in range(W)]
    def layer(name, kind, grid_tiles=None, int_grid=None):
        return {"__identifier": name, "__type": kind, "__cWid": W, "__cHei": H, "__gridSize": CELL, "__opacity": 1, "__pxTotalOffsetX": 0, "__pxTotalOffsetY": 0,
                "__tilesetDefUid": 1 if kind != "IntGrid" else None, "__tilesetRelPath": "dungeon_tiles.png" if kind != "IntGrid" else None, "iid": name.lower(),
                "levelId": 0, "layerDefUid": 10 + len(name), "pxOffsetX": 0, "pxOffsetY": 0, "visible": True, "optionalRules": [],
                "intGridCsv": int_grid or [], "autoLayerTiles": [], "seed": 1, "overrideTilesetUid": None, "gridTiles": grid_tiles or [], "entityInstances": []}
    project = {
        "__header__": {"fileType": "LDtk Project JSON", "app": "LDtk", "doc": "https://ldtk.io/json", "schema": "https://ldtk.io/files/JSON_SCHEMA.json", "appAuthor": "Sebastien 'deepnight' Benard", "appVersion": "1.5.3", "url": "https://ldtk.io"},
        "jsonVersion": "1.5.3", "defaultGridSize": CELL, "externalLevels": False,
        "defs": {"layers": [], "entities": [], "enums": [{"identifier": "TileKind", "uid": 5, "values": [{"id": "Solid"}, {"id": "Hide"}, {"id": "Ladder"}]}], "levelFields": [],
                 "tilesets": [{"__cWid": 8, "__cHei": 2, "identifier": "Dungeon", "uid": 1, "relPath": "dungeon_tiles.png", "pxWid": 8 * CELL, "pxHei": 2 * CELL,
                               "tileGridSize": CELL, "spacing": 0, "padding": 0, "tagsSourceEnumUid": 5,
                               "enumTags": [{"enumValueId": "Solid", "tileIds": [1]}, {"enumValueId": "Hide", "tileIds": [4]}, {"enumValueId": "Ladder", "tileIds": [6]}],
                               "customData": [{"tileId": 2, "data": "floor grass"}, {"tileId": 3, "data": "trigger water"}]}]},
        "levels": [{"identifier": "Level_0", "iid": "level0", "uid": 0, "worldX": 0, "worldY": 0, "pxWid": W * CELL, "pxHei": H * CELL,
                    "layerInstances": [layer("Roof", "Tiles", tiles(roof())), layer("Collision", "IntGrid", int_grid=collision), layer("Ground", "Tiles", tiles(ground()))]}],
    }
    open(os.path.join(ROOT, 'dungeon.ldtk'), 'w', encoding='utf-8', newline='\n').write(json.dumps(project, indent=1))


os.makedirs(ROOT, exist_ok=True)
png(os.path.join(ROOT, 'dungeon_tiles.png'), 8 * CELL, 2 * CELL, tile_pixel)
tiled()
ldtk()
print('examples/tilemaps: dungeon_tiles.png, dungeon.tmx, dungeon.tsx, dungeon.ldtk')
