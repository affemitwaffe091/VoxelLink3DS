#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
#include <cmath>
#include <cstdio>
#include "world.hpp"
#include "atlas.hpp"
#include "textured_mesh.hpp"
#include "shared_atlas_pica.hpp"
#include "compact_worker.hpp"
#include "atlas_fixture.hpp"
using namespace mc;
// Isolated opt-in homebrew prototype. No installation or hardware test
// requested by the specialist; ordinary HOME launch only if approved later.
int main(){
    gfxInitDefault();gfxSet3D(false);gfxSetWide(false);consoleInit(GFX_BOTTOM,nullptr);
    bool n3ds=false;APT_CheckNew3DS(&n3ds);
    if(!n3ds){puts("New 3DS required.");gfxExit();return 1;}
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){gfxExit();return 1;}
    auto* target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    if(!target){C3D_Fini();gfxExit();return 1;}
    C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
    bool ok=true;
    SharedAtlasPica gpu;
    {
        World world(2u*1024*1024,4);
        TextureAtlas atlas;ok=mc_test::atlas_fixture(world,atlas);
        CompactWorker worker;CompactMeshResult result;
        ok=ok&&gpu.initialize(atlas)&&worker.start(atlas)&&worker.submit(capture_section_mesh(world,{0,0,0}),1);
        if(ok){u64 deadline=osGetTime()+5000;while(osGetTime()<deadline&&!worker.poll(result))svcSleepThread(1000000);ok=result.generation==1&&result.mesh.stats.complete&&gpu.upload(result.pos,result.mesh);}
        worker.stop();
        printf("Shared compact atlas prototype\n%zu vertices, %zu bytes\nSTART: exit\n",result.mesh.vertices.size(),gpu.mesh_bytes());
    } // CPU world, mesh and atlas retired after successful upload.
    if(ok){
        C3D_Mtx proj;Mtx_PerspTilt(&proj,C3D_AngleFromDegrees(65),400.0f/240.0f,.1f,80.f,false);
        float angle=0;
        while(aptMainLoop()){
            hidScanInput();if(hidKeysDown()&KEY_START)break;
            angle+=.004f;
            auto eye=FVec4_New(8+17*std::sin(angle),12,8+17*std::cos(angle),1);
            auto dst=FVec4_New(8,1,8,1),up=FVec4_New(0,1,0,0);
            C3D_Mtx view,mvp;Mtx_LookAt(&view,eye,dst,up,false);Mtx_Multiply(&mvp,&proj,&view);
            if(C3D_FrameBegin(C3D_FRAME_SYNCDRAW)){
                C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x405f88ff,0);
                C3D_FrameDrawOn(target);
                gpu.draw({0,0,0},mvp);
                gpu.draw({0,0,0},mvp,true);
                C3D_FrameEnd(0);
            }
        }
    }
    gpu.release();
    C3D_Fini();gfxExit();return ok?0:1;
}
#endif
