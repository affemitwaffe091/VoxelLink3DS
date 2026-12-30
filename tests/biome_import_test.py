#!/usr/bin/env python3
"""Original generated neutral climate map tests, no proprietary resource."""
import importlib.util,pathlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("tints",ROOT/"tools/import_biome_tints.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
# pixel values encode coordinates exactly, not real game texture/art
m=bytes(v for y in range(256) for x in range(256) for v in (x,y,5))
maps={k:m for k in ("grass","foliage","dry_foliage")}
assert module.climate_color(0,0,m)=="ffff05"
assert module.climate_color(1,1,m)=="000005"
assert module.climate_color(.5,.5,m)=="7fbf05"
assert module.biome_colors({"temperature":.5,"downfall":.5,"effects":{"water_color":"#121212"}},maps)==["7fbf05","121212","7fbf05","7fbf05","-","-","-"]
assert module.biome_colors({"temperature":.5,"downfall":.5,"effects":{"grass_color_modifier":"swamp","foliage_color":0x112233},"attributes":{"minecraft:visual/sky_color":"#445566","minecraft:visual/fog_color":"#112233","minecraft:visual/water_fog_color":{"modifier":"multiply","value":2}}},maps)==["-","-","112233","7fbf05","445566","112233","-"]
print("generated neutral biome climate lookup and unsupported modifier handling PASS")
