#include "launcher_server_pack_job.hpp"
#include <fstream>
#include <map>
#include <set>
namespace mc {
namespace {
constexpr uint64_t server_budget=12u*1024u*1024u,total_budget=16u*1024u*1024u;
bool account(const TextureOverridePatch& patch,const ItemIconOverlay& icons,const PackSoundOverlay& sounds,uint64_t& bytes,uint64_t cap){
    if(patch.tiles.size()>native_texture_override_cap||icons.size()>4096||sounds.size()>256)return false;
    auto add=[&](uint64_t n){if(n>cap-bytes)return false;bytes+=n;return true;};
    if(!add(uint64_t(patch.tiles.size())*sizeof(TextureTilePatch))||
       !add(uint64_t(icons.size())*(sizeof(ItemIconReplacement)+96)))return false;
    for(const auto& row:sounds)if(row.second.size()>cap/sizeof(int16_t)||!add(uint64_t(row.second.size())*sizeof(int16_t)+128))return false;
    return true;
}
}
bool combine_server_pack_layers(const TextureOverridePatch& local,const ItemIconOverlay& local_icons,const PackSoundOverlay& local_sounds,
                                const std::vector<ServerPackLayer>& layers,ServerPackMerge& output){
    if(layers.size()>16)return false;
    uint64_t local_bytes=0,server_bytes=0;
    if(!account(local,local_icons,local_sounds,local_bytes,total_budget))return false;
    for(const auto& layer:layers)if(!account(layer.patch,layer.icons,layer.sounds,server_bytes,server_budget))return false;
    if(server_bytes>total_budget-local_bytes)return false;
    ServerPackMerge next;std::map<uint32_t,TextureTilePatch> merged;
    auto add=[&](const TextureOverridePatch& patch){
        if(patch.catalog_tiles){
            if(next.patch.catalog_tiles&&next.patch.catalog_tiles!=patch.catalog_tiles)return false;
            next.patch.catalog_tiles=patch.catalog_tiles;
        }
        std::set<uint32_t> seen;
        for(const auto& tile:patch.tiles){
            if(!patch.catalog_tiles||!tile.id||tile.id>=patch.catalog_tiles||!seen.insert(tile.id).second)return false;
            auto current=merged.find(tile.id);
            if(current!=merged.end()&&current->second.before!=tile.before)return false;
            merged[tile.id]=tile;
        }
        return merged.size()<=native_texture_override_cap;
    };
    if(!add(local))return false;
    next.icons=local_icons;next.sounds=local_sounds;
    for(const auto& layer:layers){
        if(!add(layer.patch))return false;
        for(const auto& row:layer.icons)next.icons[row.first]=row.second;
        for(const auto& row:layer.sounds)next.sounds[row.first]=row.second;
        next.server_sound|=!layer.sounds.empty();
        if(next.icons.size()>4096||next.sounds.size()>256)return false;
    }
    for(const auto& row:merged)if(row.second.before!=row.second.after)next.patch.tiles.push_back(row.second);
    output=std::move(next);return true;
}
#ifdef __3DS__
void LauncherServerPackJob::run(){
    download_server_pack(progress,"sdmc:/voxellink-auth-ca.pem","sdmc:/voxellink-server-packs",request.offer,archive,path);
    if(progress.state.load()==ResourceState::complete&&!progress.cancel.load()){
        std::ifstream input(base,std::ios::binary);std::set<std::string> extra;
        projected=input&&decode_pack_sounds(archive,sounds,extra)&&build_native_pack_patch(path,input,patch,report,true,&icons,&extra,generated?&generated_catalog:nullptr);
    }
    done.store(true,std::memory_order_release);
}
#endif
}
