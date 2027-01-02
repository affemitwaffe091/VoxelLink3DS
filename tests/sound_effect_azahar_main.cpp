#include <3ds.h>
#include "official_audio.hpp"
#include "neutral_audio.hpp"
#include <cstdio>
namespace {
constexpr const char* root="sdmc:/voxellink-sound-proof";
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    bool loaded=false,ready=false,played=false;unsigned peak=0;uint64_t refresh=0;size_t first_count=0,second_count=0;
    {
        mc::OfficialAudio effects;mc::NativeCueAudio audio;audio.set_volume(40);
        while(aptMainLoop()){
            hidScanInput();u32 key=hidKeysDown();uint64_t now=osGetTime();
            if(!loaded&&(key&(KEY_A|KEY_TOUCH))){effects.load(root);loaded=true;}
            if(loaded&&!ready&&now-refresh>=100){float v1,p1,v2,p2;
                auto* first=effects.find_weighted("minecraft:block.stone.step",19,v1,p1);
                if(first)first_count=first->size();
                auto* second=effects.find_weighted("minecraft:block.wood.step",19,v2,p2);
                // Requery after the second request drains its local completion; returned
                // pointers always remain valid through same-call copy only.
                if(second)second_count=second->size();
                ready=first_count&&second_count;if(ready)audio.start();
            }
            if(ready&&!played&&(key&(KEY_X|KEY_TOUCH))){float volume,pitch;
                auto* a=effects.find_weighted("minecraft:block.stone.step",19,volume,pitch);
                bool one=a&&audio.play_effect(*a,0.8f,1,-1.f,1.f);
                auto* b=effects.find_weighted("minecraft:block.wood.step",19,volume,pitch);
                bool two=b&&audio.play_effect(*b,0.8f,2,1.f,1.25f);
                peak=audio.active_server_voices();played=one&&two&&peak==2;
                if(auto* f=std::fopen("sdmc:/voxellink-sound-proof/result.txt","w")){std::fprintf(f,"mem=%lu\nweighted_stone_samples=%zu\nweighted_wood_samples=%zu\ncache=%u\nqueued_concurrent=%u\npeak=%u\n",(unsigned long)osGetMemRegionSize(MEMREGION_APPLICATION),first_count,second_count,effects.extended_cached(),played,peak);std::fclose(f);}
            }
            if(key&KEY_START)break;
            if(now-refresh>=200){refresh=now;consoleClear();std::puts("VoxelLink3DS\nOffline short effect proof\n\nNo network or account.\nOnly local verified short effects.\n");
                if(!loaded)std::puts("A or tap: load metadata");else if(!ready)std::puts("Worker loading two samples...");else if(!played)std::puts("X or tap: play both effects\nLeft stone / Right wood");else std::printf("Concurrent NDSP voices: %u\nCache %u\nSTART exit\n",peak,effects.extended_cached());}
            gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
        }
        effects.stop_extended();audio.stop();
    }
    gfxExit();return 0;
}
