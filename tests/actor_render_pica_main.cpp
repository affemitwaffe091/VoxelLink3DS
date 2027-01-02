#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include "actor_skins.hpp"
#include "shared_atlas_pica.hpp"
#include "particle_visuals.hpp"
#include "dynamic_textured_batch.hpp"
#include "item_icons.hpp"
#include "native_item_projection.hpp"
#include "vshader_shbin.h"
using namespace mc;
namespace {
constexpr const char* root="sdmc:/voxellink-resource-proof/native-assets-779-v3/";
constexpr const char* receipt="sdmc:/voxellink-actor-render-proof6.txt";
void note(const char* label,unsigned a=0,unsigned b=0){
 if(auto* f=std::fopen(receipt,"a")){std::fprintf(f,"%s %u %u\n",label,a,b);std::fclose(f);}
}
bool idle(){if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK))return false;C3D_FrameEnd(GX_CMDLIST_FLUSH);return true;}
void append(TexturedMesh& batch,std::vector<TexturedVertex>& blend,const ActorSkinMesh& actor){
 if(!actor.supported||!actor.mesh.stats.complete)return;
 const auto& m=actor.mesh;const auto split=m.vertices.begin()+m.stats.opaque_vertices;
 batch.vertices.insert(batch.vertices.end(),m.vertices.begin(),split);blend.insert(blend.end(),split,m.vertices.end());
 batch.stats.quads+=m.stats.quads;batch.stats.faces+=m.stats.faces;
}
}
int main(){
 gfxInitDefault();gfxSet3D(false);gfxSetWide(false);consoleInit(GFX_BOTTOM,nullptr);
 if(auto* f=std::fopen(receipt,"w"))std::fclose(f);
 const auto memory=osGetMemRegionSize(MEMREGION_APPLICATION);note("memory",memory);
 bool n3ds=false;APT_CheckNew3DS(&n3ds);
 if(!n3ds||memory!=178u*1024u*1024u){note("memory gate");gfxExit();return 1;}
 osSetSpeedupEnable(true);
 ActorSkinCatalog catalog;std::ifstream source("sdmc:/voxellink-actor-families-779.vae",std::ios::binary);
 if(!source||!catalog.load(source,779)||catalog.models()!=163||catalog.equipment()!=30){note("catalog failure");gfxExit();return 1;}
 note("catalog models atlas",catalog.models(),catalog.atlas().side());
 static ItemIcons icons;std::array<uint8_t,32> digest{};
 std::ifstream icon_file(std::string(root)+"item-icons-native.vii",std::ios::binary|std::ios::ate);
 bool icon_ready=false;if(icon_file&&native_item_source_digest(779,digest)){
  const auto length=icon_file.tellg();
  if(length>0&&length<8*1024*1024){std::vector<uint8_t> data(size_t(length),0);icon_file.seekg(0);
   if(icon_file.read(reinterpret_cast<char*>(data.data()),data.size()))icon_ready=icons.load(data.data(),data.size(),779,digest);}
 }
 note("icon catalog",icon_ready?icons.count():0);
 // Original diagnostic player skin, not an account skin. Deliberate bright
 // spatial markers make pose/UV/skin layers easy to distinguish on screen.
 auto skin=std::make_unique<PlayerSkinPixels>();skin->height=64;
 for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
  auto* p=skin->rgba.data()+(y*64+x)*4;
  p[0]=uint8_t(36+(x/8)*25);p[1]=uint8_t(40+(y/8)*25);p[2]=uint8_t((x/4+y/4)%2?210:110);
  p[3]=y<32?255:((x+y)%5?0:255);
 }
 if(!catalog.install_skin(0,*skin,true)){note("skin failure");gfxExit();return 1;}skin.reset();
 if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){note("C3D failure");gfxExit();return 1;}
 auto* target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
 if(!target){C3D_Fini();gfxExit();return 1;}
 C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
 auto* dvlb=DVLB_ParseFile(reinterpret_cast<u32*>(const_cast<u8*>(vshader_shbin)),vshader_shbin_size);
 shaderProgram_s fallback{};
 if(!dvlb||R_FAILED(shaderProgramInit(&fallback))||R_FAILED(shaderProgramSetVsh(&fallback,&dvlb->DVLE[0]))){note("shader failure");C3D_Fini();gfxExit();return 1;}
 C3D_BindProgram(&fallback);
 DynamicTexturedBatchPica gpu;
 if(!gpu.initialize(catalog.atlas(),4608,true)){note("batch initialize failure");shaderProgramFree(&fallback);DVLB_Free(dvlb);C3D_Fini();gfxExit();return 1;}
 const char* pages[21][4]={{"minecraft:player","minecraft:zombie","minecraft:skeleton","minecraft:creeper"},
                         {"minecraft:cow","minecraft:pig","minecraft:sheep","minecraft:chicken"},
                         {"minecraft:spider","minecraft:enderman","minecraft:villager","minecraft:armor_stand"},
                         {"minecraft:minecart","minecraft:oak_boat","minecraft:husk","minecraft:stray"},
                         {"minecraft:cow","minecraft:cow","minecraft:pig","minecraft:chicken"},
                         {"minecraft:sheep","minecraft:sheep","minecraft:armor_stand","minecraft:armor_stand"},
                         {"Sky-only daylight","Block-lit daylight","",""},
                         {"Sky-only nighttime","Block-lit nighttime","",""},
                         {"Received event visuals","Dust / crit / smoke","",""},
                         {"Distance fog OFF","Near/far and transparent","",""},
                         {"Distance fog ON","Near/far and transparent","",""},
                         {"minecraft:wolf","minecraft:cat","minecraft:fox","minecraft:rabbit"},
                         {"minecraft:horse","minecraft:bee","minecraft:squid","minecraft:iron_golem"},
                         {"minecraft:snow_golem","minecraft:slime","minecraft:player","minecraft:player"},
                         {"minecraft:player","minecraft:player","minecraft:player","minecraft:player"},
                         {"Transparent order OFF","Near red then far blue","",""},
                         {"Transparent order ON","Far blue then near red","",""},
                         {"minecraft:witch","minecraft:warden","minecraft:blaze","minecraft:breeze"},
                         {"minecraft:goat","minecraft:mooshroom","minecraft:armadillo","minecraft:sniffer"},
                         {"minecraft:fox","minecraft:frog","minecraft:axolotl","minecraft:parrot"},
                         {"minecraft:bamboo_raft","minecraft:chest_minecart","minecraft:player","minecraft:camel"}};
 TextureAtlas light_atlas;std::array<uint8_t,1024> tint;tint.fill(255);
 for(size_t i=0;i<tint.size();i+=4)tint[i]=tint[i+1]=tint[i+2]=230;
 if(!light_atlas.initialize(64,16)||!light_atlas.insert(1,tint.data(),tint.size())){note("light atlas failure");return 1;}
 for(size_t i=3;i<tint.size();i+=4)tint[i]=128;
 if(!light_atlas.insert(2,tint.data(),tint.size())){note("alpha tile failure");return 1;}
 for(size_t i=0;i<tint.size();i+=4){tint[i]=240;tint[i+1]=20;tint[i+2]=20;tint[i+3]=128;}
 if(!light_atlas.insert(3,tint.data(),tint.size())){note("red tile failure");return 1;}
 for(size_t i=0;i<tint.size();i+=4){tint[i]=20;tint[i+1]=20;tint[i+2]=240;tint[i+3]=128;}
 if(!light_atlas.insert(4,tint.data(),tint.size())){note("blue tile failure");return 1;}
 SharedAtlasPica light_gpu;
 if(!light_gpu.initialize(light_atlas,AtlasVertexPath::aligned_precise_indexed,true)){note("light shader init failure");return 1;}
 AtlasRect rect{};light_atlas.find(1,rect);
 CompactMesh panels;
 auto uv=[](float f){return int16_t(std::lround(32767*f));};
 auto panel=[&](int16_t x0,int16_t x1,unsigned loss){
    CompactVertex corners[4]={{x0,-150,768,255,255,255,255,uv(rect.u0),uv(1-rect.v1),compact_pad(2,loss)},
                            {x1,-150,768,255,255,255,255,uv(rect.u1),uv(1-rect.v1),compact_pad(2,loss)},
                            {x1,150,768,255,255,255,255,uv(rect.u1),uv(1-rect.v0),compact_pad(2,loss)},
                            {x0,150,768,255,255,255,255,uv(rect.u0),uv(1-rect.v0),compact_pad(2,loss)}};
    for(auto i:{0,1,2,0,2,3})panels.vertices.push_back(corners[i]);
 };
 panel(24,245,230);panel(-245,-24,0);panels.stats.opaque_vertices=12;panels.stats.quads=2;panels.stats.faces=2;
 if(!light_gpu.upload({},panels)){note("light upload failure");return 1;}
 CompactMesh fog_panels;
 auto fog_panel=[&](int16_t x0,int16_t x1,int16_t y0,int16_t y1,int16_t z,uint32_t tile){
   AtlasRect r{};if(!light_atlas.find(tile,r))return;
   CompactVertex corners[4]={{x0,y0,z,255,255,255,255,uv(r.u0),uv(1-r.v1),2},
                             {x1,y0,z,255,255,255,255,uv(r.u1),uv(1-r.v1),2},
                             {x1,y1,z,255,255,255,255,uv(r.u1),uv(1-r.v0),2},
                             {x0,y1,z,255,255,255,255,uv(r.u0),uv(1-r.v0),2}};
   for(auto i:{0,1,2,0,2,3})fog_panels.vertices.push_back(corners[i]);
 };
 fog_panel(576,691,282,397,512,1);fog_panel(26,371,333,678,1536,1);
 fog_panels.stats.opaque_vertices=12;
 fog_panel(576,691,115,230,512,2);fog_panel(26,371,-166,179,1536,2);
 fog_panels.stats.quads=4;fog_panels.stats.faces=4;
 if(!light_gpu.upload({0,0,1},fog_panels)){note("fog upload failure");return 1;}
 CompactMesh order_panels;
 auto order_panel=[&](int16_t z,int16_t half,uint32_t tile){AtlasRect r{};if(!light_atlas.find(tile,r))return;
   CompactVertex c[4]={{int16_t(-half),int16_t(-half),z,255,255,255,255,uv(r.u0),uv(1-r.v1),2},
    {half,int16_t(-half),z,255,255,255,255,uv(r.u1),uv(1-r.v1),2},{half,half,z,255,255,255,255,uv(r.u1),uv(1-r.v0),2},
    {int16_t(-half),half,z,255,255,255,255,uv(r.u0),uv(1-r.v0),2}};
   for(auto i:{0,1,2,0,2,3})order_panels.vertices.push_back(c[i]);};
 order_panel(512,128,3);order_panel(1024,256,4);order_panels.stats.quads=2;order_panels.stats.faces=2;
 if(!light_gpu.upload({0,0,2},order_panels)||!light_gpu.upload({0,0,3},order_panels)||!light_gpu.order_transparent({0,0,3},{0,0,1},true)){note("ordered upload failure");return 1;}
 note("sorted index bytes",light_gpu.sorted_index_bytes());
 static ParticleVisuals particles;
 auto* particle_vbo=static_cast<MeshVertex*>(linearAlloc(ParticleVisuals::capacity*6*sizeof(MeshVertex)));
 if(!particle_vbo){note("particle buffer failure");return 1;}
 const int flat_uniform=shaderInstanceGetUniformLocation(fallback.vertexShader,"projection");
 unsigned page=9,frames=0,failures=0;bool hand_on=true,exit=false;uint64_t revision=catalog.revision();
 auto display=[](const char* name){return std::strncmp(name,"minecraft:",10)==0?name+10:name;};
 auto show=[&](){consoleClear();printf("VoxelLink actor rendering proof\n178 MiB / native PICA batch\nPage %u: %s\n%s\n%s\n%s\nHand %s\n\nTouch top left: next page\nTouch top right: toggle hand\nTouch bottom: exit\nSTART: exit\n",page+1,display(pages[page][0]),display(pages[page][1]),display(pages[page][2]),display(pages[page][3]),hand_on?"on":"off");};
 show();note("page",page+1,hand_on);
 C3D_Mtx projection,view,mvp;
 Mtx_PerspTilt(&projection,C3D_AngleFromDegrees(65),400.f/240.f,.1f,80.f,false);
 Mtx_LookAt(&view,FVec4_New(0,0,0,1),FVec4_New(0,0,1,1),FVec4_New(0,1,0,0),false);
 Mtx_Multiply(&mvp,&projection,&view);
 while(aptMainLoop()&&!exit){
  hidScanInput();const u32 down=hidKeysDown();
  if(down&KEY_START)break;
  if(down&KEY_A){page=(page+1)%21;show();note("page",page+1,hand_on);}
  if(down&KEY_B){hand_on=!hand_on;show();note("hand",hand_on);}
  if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);
   if(t.py>=180){exit=true;continue;}
   if(t.px<160){page=(page+1)%21;show();note("page",page+1,hand_on);}
   else{hand_on=!hand_on;show();note("hand",hand_on);}
  }
  if(!idle()){if(++failures>240)break;svcSleepThread(1000000);continue;}
  if((page>=6&&page<=10)||page==15||page==16){
    size_t vertices=0;
    if(page==8){
      if(frames%120==0||particles.size()==0){
        ParticleEvent779 e;e.position={0,0,3.8};e.spread={.5,.4,.3};e.speed={.22,.25,.1};e.count=12;
        e.options.type=21;e.options.color_known=true;e.options.color=0x22ff99;particles.add(e,{},frames*16);
        e.options.type=13;e.options.color_known=false;particles.add(e,{},frames*16);
        e.options.type=72;particles.add(e,{},frames*16);
      }
      const auto v=particles.build({},{0,0,1},frames*16);vertices=v.size();
      if(vertices){std::copy(v.begin(),v.end(),particle_vbo);if(R_FAILED(GSPGPU_FlushDataCache(particle_vbo,vertices*sizeof(MeshVertex))))vertices=0;}
    }
    if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){if(++failures>240)break;continue;}
    C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x809cc1ff,0);C3D_FrameDrawOn(target);
    if(page<8){light_gpu.distance_fog(false,0,1,0);light_gpu.sky_daylight(page==6?1.f:0.f);light_gpu.draw({},mvp);}
    else if(page==15||page==16){light_gpu.distance_fog(false,0,1,0);light_gpu.sky_daylight(1);light_gpu.draw({0,0,page==15?2:3},mvp,true);}
    else if(page>=9){
      C3D_Mtx cam,fog_mvp;Mtx_LookAt(&cam,FVec4_New(2,1,0,1),FVec4_New(2,1,1,1),FVec4_New(0,1,0,0),false);
      Mtx_Multiply(&fog_mvp,&projection,&cam);
      light_gpu.sky_daylight(1);light_gpu.distance_fog(page==10,2.5f,5.f,0x2060a0ff);
      light_gpu.draw({0,0,1},fog_mvp,false);light_gpu.draw({0,0,1},fog_mvp,true);
    }
    else if(vertices){
      C3D_BindProgram(&fallback);auto* attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);
      for(int i=0;i<6;++i)C3D_TexEnvInit(C3D_GetTexEnv(i));
      auto* tev=C3D_GetTexEnv(0);C3D_TexEnvSrc(tev,C3D_Both,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(tev,C3D_Both,GPU_REPLACE);
      C3D_CullFace(GPU_CULL_NONE);C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_COLOR);
      C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
      auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,particle_vbo,sizeof(MeshVertex),2,0x10);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,flat_uniform,&mvp);C3D_DrawArrays(GPU_TRIANGLES,0,vertices);
    }
    C3D_FrameEnd(0);++frames;if(frames%120==0)note("submitted light/particles",page,vertices);gspWaitForVBlank();continue;
  }
  catalog.begin_items();ModTexturePixels item{};ItemIconKind kind{};
  if(!icon_ready||!icons.lookup(1032,item,kind)){for(size_t i=0;i<item.size();i+=4){item[i]=80;item[i+1]=180;item[i+2]=230;item[i+3]=255;}kind=ItemIconKind::flat;}
  const int arrow=catalog.item_tile(1032,item,false);
  ModTexturePixels block{};ItemIconKind block_kind{};
  if(!icon_ready||!icons.lookup(1,block,block_kind)){block=item;block_kind=ItemIconKind::block_swatch;}
  const int stone=catalog.item_tile(1,block,true);
  TexturedMesh batch;std::vector<TexturedVertex> blend;
  // Neutral visual fixture only; ordinary application reads actual equipment.
  static std::array<EntitySurvival779,4> gear_fixture;
  for(unsigned i=0;i<4;i++){
   ActorSkinInput a;a.exact_name=pages[page][i];a.position={2.8-1.86*i,-1.0,5.1};
   a.yaw=float(frames%400)*.9f;a.head_yaw=a.yaw+20*std::sin(float(frames)*.04f);
   a.head_pitch=10*std::sin(float(frames)*.03f);a.walk_phase=float(frames)*.11f;
   a.moving=true;a.default_adult_scale_verified=true;
   if(page==4){a.animal_variant=i==0?AnimalAppearance::cold:AnimalAppearance::warm;if(i==3){a.baby_known=true;a.baby=true;}}
   if(page==5){if(i<2){a.sheep_wool_known=true;a.sheep_dye=14;a.sheared=i==1;}else{a.armor_stand_flags_known=true;a.armor_stand_flags=i==2?4:9;a.joint_mask=1;a.joint_pose[0]={15,30,0};}}
   if(page==11){if(i==0){a.named_variant="minecraft:wolf_snowy";a.tamed=true;a.collar_known=true;a.collar_dye=14;a.rest_pose=ActorRestPose::sitting;}else if(i==1){a.named_variant="minecraft:cat_calico";a.tamed=true;a.collar_known=true;a.collar_dye=3;}else if(i==2)a.named_variant="minecraft:fox_snow";else a.named_variant="minecraft:rabbit_black";}
   if(page==12&&i==0)a.named_variant="minecraft:horse_gray";
   if(page==12&&i==1)a.named_variant="minecraft:bee_nectar";
   if(page==13){if(i==0){a.pumpkin_known=true;a.pumpkin=true;}else if(i==1)a.scale_multiplier=2;else a.skin_slot=0;}
   if(page==14){
    a.skin_slot=0;a.survival=&gear_fixture[i];auto& fixture=gear_fixture[i];fixture.equipment_known=0;
    if(i==0||i==1){for(unsigned slot=2;slot<=5;++slot){fixture.equipment_known|=1u<<slot;fixture.equipment[slot].item=1096-slot;fixture.equipment[slot].count=1;}
      if(i==1){a.armor_dye_known=0x3c;for(auto& color:a.armor_dye)color=0x2066dd;}}
    else if(i==2){fixture.equipment_known=1<<5;fixture.equipment[5].item=1024;fixture.equipment[5].count=1;}
    else{fixture.equipment_known=1<<4;fixture.equipment[4].item=997;fixture.equipment[4].count=1;}
    a.use_hand=i%2;a.use_pose=i<2?HeldUsePose::eat:HeldUsePose::bow;a.main_hand_tile=arrow;a.off_hand_tile=stone;
   }
   if(page==20&&i==2)a.riding=true;
   if(page==0&&i==0){a.skin_slot=0;a.main_hand_tile=arrow;a.attack=.5+.5*std::sin(float(frames)*.08f);a.hurt=frames%140<12?.5f:0;}
   append(batch,blend,catalog.build(a,{}));
  }
  ActorItemInput dropped;dropped.position={0,-1.,3.8};dropped.yaw=float(frames)*3;dropped.count=12;dropped.tile=stone;dropped.block=true;dropped.bob=.05f*std::sin(float(frames)*.05f);
  append(batch,blend,catalog.item_mesh(dropped,{}));
  batch.stats.opaque_vertices=batch.vertices.size();batch.vertices.insert(batch.vertices.end(),blend.begin(),blend.end());
  ActorViewInput hand;hand.skin_slot=0;hand.tile=arrow;hand.offhand_tile=stone;hand.offhand_block=true;
  hand.moving=true;hand.phase=float(frames)*.1f;hand.swing=.28f+.24f*std::sin(float(frames)*.125f);
  if(page==13||page==14){
    ModTexturePixels use{};ItemIconKind use_kind{};
    const uint32_t use_id=page==13?1030:1471;
    if(icon_ready&&icons.lookup(use_id,use,use_kind)){hand.tile=catalog.item_tile(use_id,use,false);hand.block=false;}
    hand.use_hand=page==13?0:1;hand.use_pose=page==13?HeldUsePose::eat:HeldUsePose::block;
    if(page==14){hand.offhand_tile=hand.tile;hand.offhand_block=false;hand.tile=arrow;}
    hand.raise=1;hand.use_elapsed=float(frames%400)*.016f;
  }
  auto model=catalog.viewmodel(hand);
  if(!gpu.upload(batch,revision==catalog.revision()?nullptr:&catalog.atlas(),true,hand_on?&model.mesh:nullptr)){note("upload failed",frames);break;}
  revision=catalog.revision();
  if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){if(++failures>240)break;continue;}
  C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x809cc1ff,0);
  C3D_FrameDrawOn(target);gpu.draw(mvp,false);gpu.draw(mvp,true);
  if(hand_on){gpu.draw_viewmodel(mvp,false);gpu.draw_viewmodel(mvp,true);}
  C3D_FrameEnd(0);
  if(frames++==0||frames%180==0)note("submitted actor/view vertices",batch.vertices.size(),hand_on?model.mesh.vertices.size():0);
  gspWaitForVBlank();
 }
 bool drained=false;for(unsigned i=0;i<120;i++){if(idle()){drained=true;break;}svcSleepThread(1000000);}
 if(!drained){note("GPU queue retained until process exit",frames,failures);return 1;}
 light_gpu.release(&fallback);linearFree(particle_vbo);gpu.release(true,&fallback);shaderProgramFree(&fallback);DVLB_Free(dvlb);C3D_Fini();gfxExit();
 note("normal exit frames/failures",frames,failures);return 0;
}
#endif
