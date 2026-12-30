#!/usr/bin/env python3
"""Build numeric reviewed-state collision table from explicit offline observations."""
import argparse,hashlib,json,math,pathlib,struct
# Reviewed ordinary context-stable state classes only. Empty world observations
# do not establish shape for arbitrary position/entity-dependent block logic.
NAMES=set(('air cave_air void_air water stone dirt grass_block cobblestone sand gravel glass ice packed_ice blue_ice oak_planks spruce_planks birch_planks jungle_planks acacia_planks dark_oak_planks cherry_planks mangrove_planks oak_log spruce_log birch_log oak_slab spruce_slab birch_slab stone_slab smooth_stone_slab cobblestone_slab oak_stairs spruce_stairs birch_stairs stone_stairs cobblestone_stairs oak_fence spruce_fence birch_fence cobblestone_wall ladder white_carpet red_carpet white_wool black_wool bricks stone_bricks sandstone oak_trapdoor iron_trapdoor glass_pane iron_bars').split())
# Additional reviewed city and common survival blocks. State-encoded geometry
# only: avoid offset vegetation, context-dependent entity collision and dynamic
# moving states; do not infer box properties from the visual texture/model.
NAMES.update(('bedrock smooth_stone quartz_block smooth_quartz quartz_bricks cracked_stone_bricks polished_andesite bookshelf dark_oak_door oak_door spruce_door birch_door iron_door cauldron water_cauldron crafting_table red_bed furnace anvil note_block quartz_slab oak_pressure_plate stone_pressure_plate brewing_stand white_stained_glass glowstone oak_leaves birch_leaves spruce_leaves jungle_leaves acacia_leaves dark_oak_leaves gray_concrete_powder smooth_sandstone light_gray_concrete stone_brick_slab mud_bricks andesite gray_stained_glass brown_stained_glass polished_andesite_stairs waxed_exposed_copper blackstone polished_blackstone light_gray_terracotta waxed_exposed_chiseled_copper waxed_exposed_cut_copper polished_blackstone_bricks nether_bricks black_terracotta brick_slab chiseled_stone_bricks tinted_glass polished_blackstone_brick_stairs gray_concrete white_concrete deepslate_bricks cobbled_deepslate spruce_trapdoor birch_trapdoor light_blue_stained_glass polished_deepslate polished_diorite_stairs mud_brick_stairs quartz_stairs brick_stairs light_gray_stained_glass polished_deepslate_stairs dark_oak_trapdoor gray_terracotta mud granite polished_granite polished_granite_stairs iron_block clay stone_brick_wall terracotta brick_wall redstone_block brown_terracotta brown_concrete white_terracotta stone_brick_stairs end_stone_brick_stairs smooth_sandstone_stairs end_stone_bricks chest trapped_chest barrel cobweb snow snow_block torch wall_torch soul_torch soul_wall_torch oak_button stone_button oak_sign oak_wall_sign iron_ore coal_ore copper_ore diamond_ore gold_ore deepslate lapis_ore moss_block obsidian netherrack soul_sand soul_soil lava potted_blue_orchid potted_red_tulip potted_dandelion potted_poppy red_wall_banner').split())
def reviewed(report):
    result={}
    for name in sorted(NAMES):
        full='minecraft:'+name
        for s in report.get(full,{}).get('states',[]):
            i=s['id']
            if type(i)is not int or not 0<=i<=0x7fffffff or i in result:raise ValueError('invalid state')
            result[i]=full
    return result
def shape(text):
    if not text:return []
    values=[]
    for box in text.split(';'):
        f=[float(v) for v in box.split(',')]
        if len(f)!=6 or not all(math.isfinite(x) for x in f):raise ValueError('bad box')
        q=[round(v*4096) for v in f]
        if any(abs(q[i]-f[i]*4096)>1e-5 for i in range(6)):return None
        if not (0<=q[0]<q[3]<=4096 and 0<=q[1]<q[4]<=8192 and 0<=q[2]<q[5]<=4096):return None
        values.append(q)
    return values if len(values)<=16 else None
def build(report_raw,raw,proto,jar_digest):
    report=json.loads(report_raw);expected=reviewed(report);rows={};held=0;seen=set()
    for line in raw.decode().splitlines():
        if 'VLCSTATE\t' not in line:continue
        row=line.split('VLCSTATE\t',1)[1].split('\t')
        if len(row)!=6:raise ValueError('record')
        i=int(row[0]);name=row[1]
        if i not in expected or expected[i]!=name or i in seen:raise ValueError('state identity')
        seen.add(i);friction,water=map(float,row[2:4]);coll=shape(row[4]);sel=shape(row[5])
        if coll is None or sel is None or not (.1<=friction<=1 and 0<=water<=1):
            held+=1;continue
        climb=int(name=='minecraft:ladder')
        if water and name!='minecraft:water':raise ValueError('water on unsupported state')
        rows[i]=struct.pack('>IffBBBB',i,friction,water,climb,len(coll),len(sel),0)+b''.join(struct.pack('>6H',*x) for x in coll+sel)
    if seen!=set(expected):raise ValueError('incomplete reviewed state observations')
    digest=hashlib.sha256(b'VCS1\0'+bytes.fromhex(jar_digest)+hashlib.sha256(report_raw).digest()+b''.join(rows[i] for i in sorted(rows))).digest()
    table=b'VCS1'+struct.pack('>II',proto,len(rows))+digest+b''.join(rows[i] for i in sorted(rows))
    return table,{'protocol':proto,'reviewed':len(seen),'supported':len(rows),'held':held,
                  'jar_sha256':jar_digest,'report_sha256':hashlib.sha256(report_raw).hexdigest(),
                  'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest(),'bytes':len(table)}
def main():
    a=argparse.ArgumentParser()
    a.add_argument('--report',type=pathlib.Path,required=True);a.add_argument('--protocol',type=int,required=True)
    a.add_argument('--list',type=pathlib.Path);a.add_argument('--raw',type=pathlib.Path);a.add_argument('--output',type=pathlib.Path)
    a.add_argument('--jar',type=pathlib.Path);a.add_argument('--expected-jar-sha');p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff or p.report.stat().st_size>64*1024*1024:a.error('protocol/report bound')
    report=p.report.read_bytes()
    if p.list:
        p.list.write_text(''.join(f'{i}\n' for i in sorted(reviewed(json.loads(report)))));return
    if not p.raw or not p.output or not p.jar or not p.expected_jar_sha or p.raw.stat().st_size>16*1024*1024:a.error('required generation inputs or raw bound')
    with p.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    if actual!=p.expected_jar_sha.lower():a.error('jar digest')
    table,receipt=build(report,p.raw.read_bytes(),p.protocol,actual)
    p.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
