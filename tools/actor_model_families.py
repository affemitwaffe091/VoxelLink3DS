"""Independent compact actor family silhouettes and local texture references.

These models deliberately do not claim Mojang's exact Java model geometry.
The projector samples the owner's matching sheets and preserves a bounded
native cuboid representation. Current styles are adult/default approximations.
"""
def build_family_models(sheet,crop,part,humanoid,villager,quadruped,spider,horse_model,small_animal,variants=False,complete=False):
    models=[];best={}
    def add(name,height,parts):
        if not parts or len(parts)>16:raise ValueError(('actor family parts',name))
        models.append((name,(height,parts)))
    def patch(path,rect):
        w,h,rgba=sheet(path)
        x,y,X,Y=rect
        def coverage(x,y,X,Y):
            return sum(rgba[(j*w+i)*4+3]>127 for j in range(y,Y) for i in range(x,X))
        if 0<=x<X<=w and 0<=y<Y<=h and coverage(x,y,X,Y)*3>=(X-x)*(Y-y):return crop(path,rect)
        if path not in best:
            size=min(6,w,h);candidate=(0,0,0)
            for y in range(0,h-size+1,3):
                for x in range(0,w-size+1,3):
                    count=coverage(x,y,x+size,y+size)
                    if count>candidate[0]:candidate=(count,x,y)
            _,x,y=candidate;best[path]=(x,y,x+size,y+size)
        return crop(path,best[path])
    def box(path,lo,hi,pivot,group,role,rect=(8,8,16,16)):
        tile=patch(path,rect);return lo,hi,pivot,group,role,(tile,)*6
    def q(path,hw,hh,hd,bw,bh,bd,leg_h,head_y,body_y,height,tail=False,ears=False,snout=False,horns=False):
        front=-bd//2
        head=(-hw//2,head_y,front-hd+2),(hw-hw//2,head_y+hh,front+2)
        out=[box(path,*head,(0,head_y+hh//2,front+1),1,0,(4,4,12,12)),
             box(path,(-bw//2,body_y,-bd//2),(bw-bw//2,body_y+bh,bd-bd//2),(0,body_y,0),0,1,(20,12,28,20))]
        lw=max(2,bw//4);ox=bw//2-lw//2;oz=max(2,bd//2-lw)
        for j,(x,z) in enumerate(((-ox,-oz),(ox,-oz),(-ox,oz),(ox,oz))):
            out.append(box(path,(x-lw//2,0,z-lw//2),(x+lw-lw//2,leg_h,z+lw-lw//2),(x,leg_h,z),4+(j in (1,2)),4+j,(0,16,6,22)))
        if tail:out.append(box(path,(-2,body_y+bh//2,bd//2-1),(2,body_y+bh//2+4,bd//2+7),(0,body_y+bh//2,bd//2),0,8))
        if ears or horns:
            width=2 if ears else 1;rise=3 if ears else 5
            for j,x in enumerate((-hw//2+1,hw//2-1)):
                out.append(box(path,(x-width,head_y+hh-1,front-hd+3),(x+width,head_y+hh+rise,front-hd+5),(x,head_y+hh-1,front-hd+4),1,9+j,(4,4,8,8)))
        if snout:out.append(box(path,(-hw//4,head_y+1,front-hd-1),(hw//4+1,head_y+max(3,hh//2),front-hd+2),(0,head_y+hh//2,front+1),1,11,(8,8,16,16)))
        return height,out
    def long_mount(path,kind):
        if kind in ('donkey','mule','skeleton_horse','zombie_horse'):return horse_model(path)
        # Neck/hump distinguished from horse proportions.
        out=[box(path,(-4,30,-15),(4,39,-6),(0,30,-7),1,0,(8,8,16,16)),
             box(path,(-7,12,-9),(7,28,13),(0,12,0),0,1,(24,24,32,32)),
             box(path,(-4,22,-9),(4,34,-4),(0,22,-5),0,8,(8,16,16,24)),
             box(path,(-2,22,12),(2,26,19),(0,22,12),0,9)]
        for j,(x,z) in enumerate(((-5,-6),(5,-6),(-5,9),(5,9))):
            out.append(box(path,(x-2,0,z-2),(x+2,15,z+2),(x,15,z),4+(j in (1,2)),4+j))
        if kind.startswith('camel'):
            out.append(box(path,(-5,26,1),(5,32,11),(0,26,4),0,10,(32,16,40,24)))
        else:
            for j,x in enumerate((-3,3)):out.append(box(path,(x-1,38,-10),(x+1,44,-7),(x,38,-8),1,10+j))
        return 44 if kind.startswith('llama') else 40,out
    def fish(path,kind):
        if kind=='pufferfish':w,h,l=8,8,8
        elif kind in ('salmon','dolphin','nautilus','zombie_nautilus'):w,h,l=6,6,16
        elif kind=='tropical_fish':w,h,l=3,7,9
        else:w,h,l=4,5,10
        out=[box(path,(-w//2,2,-l//2),(w-w//2,2+h,l-l//2),(0,2+h//2,0),0,0,(4,4,10,10)),
             box(path,(-1,1,l//2-1),(1,h+3,l//2+6),(0,2+h//2,l//2),0,1,(12,0,18,6)),
             box(path,(-w//2-3,2,-2),(-w//2,3,3),(-w//2,2,0),2,2),
             box(path,(w//2,2,-2),(w//2+3,3,3),(w//2,2,0),3,3)]
        if kind=='dolphin':out.append(box(path,(-1,h+1,-1),(1,h+6,3),(0,h+1,0),0,4))
        elif kind=='pufferfish':
            for j,(x,z) in enumerate(((-4,-4),(4,-4),(-4,4),(4,4))):out.append(box(path,(x-1,h+1,z-1),(x+1,h+4,z+1),(x,h+1,z),0,4+j))
        else:out.append(box(path,(-1,h+1,-2),(1,h+4,3),(0,h+1,0),0,4))
        return h+4,out
    def batwing(path,kind):
        w=7 if kind=='phantom' else 4;span=17 if kind=='phantom' else 10
        out=[box(path,(-w,3,-7),(w,7,5),(0,4,0),0,1,(4,4,12,12)),
             box(path,(-3,4,-10),(3,9,-5),(0,5,-6),1,0,(0,0,6,6)),
             box(path,(-span,4,-4),(-w,5,8),(-w,4,0),2,2,(8,8,16,16)),
             box(path,(w,4,-4),(span,5,8),(w,4,0),3,3,(8,8,16,16)),
             box(path,(-2,4,5),(2,5,12),(0,4,5),0,4,(20,8,26,14))]
        return 10,out
    def pixie(path,kind):
        out=[box(path,(-4,8,-3),(4,15,3),(0,8,0),1,0,(4,0,10,6)),
             box(path,(-3,2,-2),(3,9,2),(0,3,0),0,1,(12,8,18,14)),
             box(path,(-6,2,-1),(-3,8,1),(-3,8,0),2,2),
             box(path,(3,2,-1),(6,8,1),(3,8,0),3,3),
             box(path,(-8,6,1),(-2,12,2),(-2,8,1),2,6,(16,16,22,22)),
             box(path,(2,6,1),(8,12,2),(2,8,1),3,7,(16,16,22,22))]
        return 15,out
    def cube_head(path,kind):
        if kind in ('ghast','happy_ghast'):
            out=[box(path,(-8,10,-8),(8,26,8),(0,10,0),0,0,(16,16,32,32))]
            for j in range(9):
                x=(j%3-1)*6;z=(j//3-1)*6;out.append(box(path,(x-1,0,z-1),(x+1,11,z+1),(x,11,z),4+j%2,1+j,(0,16,6,22)))
            return 26,out
        if kind in ('blaze','breeze'):
            out=[box(path,(-4,13,-4),(4,21,4),(0,13,0),1,0,(8,0,16,8))]
            for j in range(12):
                x,z=((7,0),(0,7),(-7,0),(0,-7))[j%4];y=(j//4)*6
                out.append(box(path,(x-1,y,z-1),(x+1,y+7,z+1),(0,y+3,0),0,j+1,(0,16,4,22)))
            return 21,out
        if kind in ('guardian','elder_guardian'):
            out=[box(path,(-7,3,-7),(7,17,7),(0,6,0),0,0,(8,8,20,20)),
                 box(path,(-3,7,7),(3,13,14),(0,10,7),0,1,(24,8,32,16))]
            for j,(x,z) in enumerate(((-7,-7),(7,-7),(-7,7),(7,7))):
                out.append(box(path,(x-1,15,z-1),(x+1,22,z+1),(x,15,z),0,2+j,(0,2,4,6)))
            return 22,out
        if kind in ('magma_cube','sulfur_cube'):
            out=[]
            for j in range(4):out.append(box(path,(-8,j*4,-8),(8,j*4+4,8),(0,j*4,0),0,j,(8,8,16,16)))
            return 16,out
        if kind=='shulker':
            return 16,[box(path,(-8,0,-8),(8,8,8),(0,0,0),0,0,(16,28,32,36)),
                       box(path,(-8,8,-8),(8,16,8),(0,8,0),0,1,(16,0,32,8))]
        if kind=='end_crystal':
            return 16,[box(path,(-8,0,-8),(8,2,8),(0,0,0),0,0,(0,32,16,48)),box(path,(-6,3,-6),(6,15,6),(0,9,0),0,1,(24,24,32,32)),box(path,(-3,6,-3),(3,12,3),(0,9,0),0,2,(0,0,8,8))]
        if kind=='strider':
            return 20,[box(path,(-7,6,-6),(7,20,6),(0,6,0),1,0,(8,8,16,16)),box(path,(-5,0,-2),(-1,8,2),(-3,8,0),4,4),box(path,(1,0,-2),(5,8,2),(3,8,0),5,5)]
        return 16,[box(path,(-7,0,-7),(7,14,7),(0,0,0),0,0)]
    def insect(path):
        out=[]
        for j in range(5):
            w=max(2,5-abs(2-j));z=-6+j*3
            out.append(box(path,(-w,0,z),(w,3+min(j,4-j),z+3),(0,1,z),0,j,(0,0,8,6)))
        return 6,out
    def dragon(path):
        # Large body, head/neck/tail and broad articulated wings. Exact
        # boss hitbox/part synchronization is separate from this model.
        out=[box(path,(-7,10,-28),(7,24,-14),(0,20,-14),1,0,(8,8,16,16)),
             box(path,(-5,12,-15),(5,24,-7),(0,16,-7),0,1,(20,16,32,28)),
             box(path,(-9,8,-8),(9,26,15),(0,8,0),0,2,(48,32,64,48)),
             box(path,(-40,20,-8),(-7,22,16),(-7,20,0),2,3,(64,32,80,48)),
             box(path,(7,20,-8),(40,22,16),(7,20,0),3,4,(64,32,80,48))]
        for j in range(3):out.append(box(path,(-5+j,11,14+j*8),(5-j,21-j*2,22+j*8),(0,15,14+j*8),0,5+j,(32,32,40,40)))
        for j,(x,z) in enumerate(((-7,-1),(7,-1),(-7,11),(7,11))):out.append(box(path,(x-2,0,z-2),(x+2,11,z+2),(x,11,z),4+j%2,8+j))
        return 40,out
    def wither(path):
        out=[box(path,(-4,18,-4),(4,26,4),(0,18,0),1,0,(8,0,16,8)),
             box(path,(-10,14,-3),(-4,22,3),(-7,16,0),0,1,(8,0,16,8)),
             box(path,(4,14,-3),(10,22,3),(7,16,0),0,2,(8,0,16,8)),
             box(path,(-2,2,-2),(2,19,2),(0,5,0),0,3,(24,16,32,24))]
        for i in range(3):out.append(box(path,(-9,5+i*4,-1),(9,7+i*4,1),(0,5+i*4,0),0,4+i))
        return 26,out
    def boat(path,chest=False,raft=False):
        # Open hull with actual wood/chest material references and no
        # fabricated current passenger positions.
        out=[box(path,(-7,0,-12),(7,2,12),(0,0,0),0,0,(8,8,16,16))]
        if not raft:
            for j,(lo,hi) in enumerate([((-7,2,-12),(-5,6,12)),((5,2,-12),(7,6,12)),((-7,2,-12),(7,6,-10)),((-7,2,10),(7,6,12))]):
                out.append(box(path,lo,hi,(0,0,0),0,j+1,(8,8,16,16)))
        if chest:out.append(box('chest/normal',(-5,2,1),(5,10,10),(0,2,5),0,8,(14,19,24,27)))
        return 6,out
    def cart(kind):
        path='minecart/minecart'
        out=[box(path,(-5,0,-7),(5,2,7),(0,0,0),0,0,(0,10,8,18))]
        for j,(lo,hi) in enumerate([((-5,2,-7),(-3,7,7)),((3,2,-7),(5,7,7)),((-5,2,-7),(5,7,-5)),((-5,2,5),(5,7,7))]):
            out.append(box(path,lo,hi,(0,0,0),0,j+1,(0,10,8,18)))
        cargo={'chest_minecart':'chest/normal','furnace_minecart':'block/furnace_front','hopper_minecart':'block/hopper_outside','tnt_minecart':'block/tnt_side','command_block_minecart':'block/command_block_front','spawner_minecart':'block/spawner'}
        if kind in cargo:out.append(box(cargo[kind],(-4,2,-4),(4,10,4),(0,2,0),0,8,(0,0,8,8)))
        return 7,out
    for name,path,thin,modern in [('drowned','zombie/drowned',False,True),('frostbite','zombie/frostbite',False,True),('zombified_piglin','piglin/zombified_piglin',False,True),('piglin','piglin/piglin',False,True),('piglin_brute','piglin/piglin_brute',False,True),('wither_skeleton','skeleton/wither_skeleton',True,False),('bogged','skeleton/bogged',True,False),('parched','skeleton/parched',True,True),('giant','zombie/zombie',False,True),('creaking','creaking/creaking',False,True),('copper_golem','copper_golem/copper_golem',False,True)]:
        parts=humanoid(path,thin,modern)
        if 'piglin' in name:
            parts.extend([box(path,(-6,24,-2),(-4,30,1),(-4,24,0),1,6,(8,8,12,12)),
                          box(path,(4,24,-2),(6,30,1),(4,24,0),1,7,(8,8,12,12)),
                          box(path,(-3,23,-7),(3,28,-4),(0,24,0),1,8,(12,8,18,12))])
        add(name,32,parts)
    for name,path in [('zombie_villager','zombie_villager/zombie_villager'),('witch','witch/witch'),('wandering_trader','wandering_trader/wandering_trader'),('pillager','illager/pillager'),('vindicator','illager/vindicator'),('evoker','illager/evoker'),('illusioner','illager/illusioner')]:
        h,parts=villager(path)
        if name=='witch':parts.extend([box(path,(-7,32,-7),(7,34,7),(0,32,0),1,7,(0,64,12,76)),box(path,(-4,34,-4),(4,41,4),(0,32,0),1,8,(0,64,12,76)),box(path,(-2,41,-2),(2,46,2),(0,32,0),1,9,(0,64,12,76))]);h=46
        add(name,h,parts)
    add('warden',40,[box('warden/warden',(-6,28,-5),(6,40,5),(0,28,0),1,0,(8,8,20,20)),box('warden/warden',(-9,9,-5),(9,29,5),(0,9,0),0,1,(32,16,44,28)),box('warden/warden',(-15,5,-3),(-9,26,3),(-9,26,0),2,2),box('warden/warden',(9,5,-3),(15,26,3),(9,26,0),3,3),box('warden/warden',(-7,0,-3),(-1,12,3),(-4,12,0),4,4),box('warden/warden',(1,0,-3),(7,12,3),(4,12,0),5,5),box('warden/warden',(-12,33,-2),(-6,38,2),(-6,33,0),1,6),box('warden/warden',(6,33,-2),(12,38,2),(6,33,0),1,7)])
    for name,path in [('allay','allay/allay'),('vex','illager/vex')]:h,parts=pixie(path,name);add(name,h,parts)
    h,parts=spider('spider/cave_spider');add('cave_spider',h,parts)
    for name,path in [('magma_cube','slime/magmacube'),('ghast','ghast/ghast'),('happy_ghast','ghast/happy_ghast'),('blaze','blaze/blaze'),('breeze','breeze/breeze'),('guardian','guardian/guardian'),('elder_guardian','guardian/guardian_elder'),('shulker','shulker/shulker'),('strider','strider/strider'),('end_crystal','end_crystal/end_crystal')]:
        h,parts=cube_head(path,name);add(name,h,parts)
    for name,path in [('silverfish','silverfish/silverfish'),('endermite','endermite/endermite')]:h,parts=insect(path);add(name,h,parts)
    h,parts=wither('wither/wither');add('wither',h,parts)
    h,parts=dragon('enderdragon/dragon');add('ender_dragon',h,parts)
    for name,path,kwargs in [
      ('goat','goat/goat',(6,7,7,8,9,14,10,15,10,29,True,False,True,True)),
      ('turtle','turtle/turtle',(5,4,5,12,5,16,3,4,3,9,True,False,True,False)),
      ('frog','frog/frog_temperate',(7,5,6,9,5,10,3,4,3,9,False,False,False,False)),
      ('axolotl','axolotl/axolotl_lucy',(7,4,6,8,4,12,3,3,3,8,True,True,False,False)),
      ('hoglin','hoglin/hoglin',(10,10,10,12,12,18,8,13,8,25,True,True,True,True)),
      ('zoglin','hoglin/zoglin',(10,10,10,12,12,18,8,13,8,25,True,True,True,True)),
      ('panda','panda/panda',(9,8,8,14,10,17,7,14,7,25,False,True,True,False)),
      ('polar_bear','bear/polarbear',(9,8,8,14,11,20,9,16,9,27,False,True,True,False)),
      ('sniffer','sniffer/sniffer',(12,10,10,15,12,22,8,12,8,24,True,False,True,False)),
      ('armadillo','armadillo/armadillo',(5,5,5,10,9,14,3,7,3,14,True,False,True,False))]:
        h,parts=q(path,*kwargs);add(name,h,parts)
    h,parts=quadruped('cow/mooshroom_red',(8,8,6),(10,8,16),(4,8,4),13,8,23,((0,0),(18,4),(0,16)))
    for j,(x,z) in enumerate(((-3,1),(3,5),(0,-4))):
        parts.append(box('block/red_mushroom_block',(x-2,16,z-2),(x+2,18,z+2),(0,16,0),0,8+j,(0,0,16,16)))
    add('mooshroom',h,parts)
    h,parts=small_animal('cat/ocelot','cat');add('ocelot',h,[piece for piece in parts if piece[4]!=12])
    for name,path in [('llama','llama/llama_creamy'),('trader_llama','llama/llama_brown'),('donkey','horse/donkey'),('mule','horse/mule'),('skeleton_horse','horse/horse_skeleton'),('zombie_horse','horse/horse_zombie'),('camel','camel/camel'),('camel_husk','camel/camel_husk')]:
        h,parts=long_mount(path,name);add(name,h,parts)
    # Glow squid shares the same elongated tentacle family with its own sheet.
    path='squid/glow_squid';parts=[box(path,(-5,10,-5),(5,23,5),(0,10,0),0,0,(12,4,20,12))]
    for j,(x,z) in enumerate(((-4,-4),(0,-5),(4,-4),(5,0),(4,4),(0,5),(-4,4),(-5,0))):parts.append(box(path,(x-1,0,z-1),(x+1,11,z+1),(x,11,z),4+j%2,j+1,(48,4,56,12)))
    add('glow_squid',23,parts)
    for name,path in [('dolphin','dolphin/dolphin'),('cod','fish/cod'),('salmon','fish/salmon'),('pufferfish','fish/pufferfish'),('tropical_fish','fish/tropical_a'),('tadpole','tadpole/tadpole')]:
        h,parts=fish(path,name);add(name,h,parts)
    for name,path in [('bat','bat/bat'),('phantom','phantom/phantom'),('parrot','parrot/parrot_red_blue')]:
        h,parts=batwing(path,name);add(name,h,parts)
    woods=('acacia','birch','cherry','dark_oak','jungle','mangrove','oak','pale_oak','poplar','spruce','bamboo')
    for wood in woods:
        for chest in (False,True):
            name=wood+('_chest' if chest else '')+('_raft' if wood=='bamboo' else '_boat')
            if name=='oak_boat':continue
            h,parts=boat(('chest_boat/' if chest else 'boat/')+wood,chest,wood=='bamboo');add(name,h,parts)
    for name,path in [('nautilus','nautilus/nautilus'),('zombie_nautilus','nautilus/zombie_nautilus')]:
        parts=[box(path,(-8,3,-7),(8,18,8),(0,6,0),0,0,(16,16,24,24)),
               box(path,(-5,2,-12),(5,11,-6),(0,4,-6),1,1,(32,16,40,24))]
        for j,x in enumerate((-4,-1,1,4)):parts.append(box(path,(x-1,0,-18),(x+1,4,-10),(x,4,-10),4+j%2,3+j,(0,16,8,24)))
        add(name,18,parts)
    add('sulfur_cube',16,[box('sulfur_cube/sulfur_cube_inner_small',(-5,3,-5),(5,13,5),(0,3,0),0,0,(8,8,16,16)),
                         box('sulfur_cube/sulfur_cube_outer_small',(-8,0,-8),(8,16,8),(0,0,0),0,1,(8,8,16,16))])
    add('cushion',4,[box('cushion/white_cushion',(-8,0,-8),(8,4,8),(0,0,0),0,0,(8,8,16,16))])
    add('mannequin',32,humanoid('player/wide/steve'))
    add('fishing_bobber',4,[box('fishing/fishing_hook',(-2,0,-2),(2,4,2),(0,0,0),0,0,(0,0,8,8))])
    for name in ('chest_minecart','furnace_minecart','hopper_minecart','tnt_minecart','command_block_minecart','spawner_minecart'):
        h,parts=cart(name);add(name,h,parts)
    if complete:
        path='illager/ravager'
        # Independent broad quadruped silhouette: wide shoulders, low head,
        # muzzle and paired horns, owner-local actual skin patches.
        h,parts=q(path,14,12,12,19,15,28,12,16,12,32,True,False,True,True)
        parts.append(box(path,(-11,11,-11),(11,27,10),(0,12,0),0,13,(20,20,36,36)))
        add('ravager',h,parts)
        path='illager/evoker_fangs'
        parts=[box(path,(-5,0,-5),(5,3,5),(0,0,0),0,0,(0,0,10,8)),
               box(path,(-5,2,-4),(-1,15,4),(-4,3,0),0,1,(4,8,12,20)),
               box(path,(1,2,-4),(5,15,4),(4,3,0),0,2,(4,8,12,20)),
               box(path,(-4,6,-3),(-1,16,3),(-4,3,0),0,3,(12,8,16,20)),
               box(path,(1,6,-3),(4,16,3),(4,3,0),0,4,(12,8,16,20))]
        add('evoker_fangs',16,parts)
    if variants:
        for variant in ('cold','warm'):
            h,parts=q('frog/frog_'+variant,7,5,6,9,5,10,3,4,3,9,False,False,False,False);add('frog_'+variant,h,parts)
        for variant in ('wild','gold','cyan','blue'):
            h,parts=q('axolotl/axolotl_'+variant,7,4,6,8,4,12,3,3,3,8,True,True,False,False);add('axolotl_'+variant,h,parts)
        for base in ('llama','trader_llama'):
            for variant in ('creamy','white','brown','gray'):
                if (base=='llama' and variant=='creamy') or (base=='trader_llama' and variant=='brown'):continue
                h,parts=long_mount('llama/llama_'+variant,base);add(base+'_'+variant,h,parts)
        for variant in ('blue','green','grey','yellow_blue'):
            h,parts=batwing('parrot/parrot_'+variant,'parrot');add('parrot_'+variant,h,parts)
        h,parts=quadruped('cow/mooshroom_brown',(8,8,6),(10,8,16),(4,8,4),13,8,23,((0,0),(18,4),(0,16)))
        for j,(x,z) in enumerate(((-3,1),(3,5),(0,-4))):parts.append(box('block/brown_mushroom_block',(x-2,16,z-2),(x+2,18,z+2),(0,16,0),0,8+j,(0,0,16,16)))
        add('mooshroom_brown',h,parts)
        for variant in ('exposed','weathered','oxidized'):
            add('copper_golem_'+variant,32,humanoid('copper_golem/copper_golem_'+variant,False,True))
        for variant in ('aggressive','brown','lazy','playful','weak','worried'):
            h,parts=q('panda/panda_'+variant,9,8,8,14,10,17,7,14,7,25,False,True,True,False);add('panda_'+variant,h,parts)
        path='nautilus/zombie_nautilus_coral';parts=[box(path,(-8,3,-7),(8,18,8),(0,6,0),0,0,(16,16,24,24)),box(path,(-5,2,-12),(5,11,-6),(0,4,-6),1,1,(32,16,40,24))]
        for j,x in enumerate((-4,-1,1,4)):parts.append(box(path,(x-1,0,-18),(x+1,4,-10),(x,4,-10),4+j%2,3+j,(0,16,8,24)))
        add('zombie_nautilus_coral',18,parts)
    return models
