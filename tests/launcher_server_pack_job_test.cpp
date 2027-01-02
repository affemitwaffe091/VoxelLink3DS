#include "launcher_server_pack_job.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TextureTilePatch one,two;one.id=1;one.before.fill(7);one.after.fill(10);two.id=2;two.before.fill(9);two.after.fill(20);
    TextureOverridePatch local{{one},10};ItemIconOverlay local_icons;local_icons[1].pixels.fill(11);PackSoundOverlay local_sounds{{"one",{1}}};
    ServerPackLayer low,high;low.patch={{one,two},10};low.patch.tiles[0].after.fill(30);
    low.icons[1].pixels.fill(22);low.sounds["one"]={2};high.patch={{one},10};high.patch.tiles[0].after.fill(40);
    high.icons[1].pixels.fill(33);high.sounds["two"]={3};
    ServerPackMerge result;assert(combine_server_pack_layers(local,local_icons,local_sounds,{low,high},result));
    assert(result.patch.tiles.size()==2&&result.patch.tiles[0].before[0]==7&&result.patch.tiles[0].after[0]==40&&result.patch.tiles[1].after[0]==20);
    assert(result.icons[1].pixels[0]==33&&result.sounds["one"][0]==2&&result.sounds["two"][0]==3&&result.server_sound);
    high.patch.tiles[0].before[0]=6;
    assert(!combine_server_pack_layers(local,local_icons,local_sounds,{low,high},result)&&result.patch.tiles[0].after[0]==40);
    high.patch.tiles[0].before=one.before;high.patch.catalog_tiles=11;
    assert(!combine_server_pack_layers(local,local_icons,local_sounds,{low,high},result));
    assert(combine_server_pack_layers(local,local_icons,local_sounds,{},result)&&result.patch.tiles[0].after[0]==10&&!result.server_sound&&result.sounds["one"][0]==1);
    low.sounds["huge"].resize(6u*1024u*1024u+1);
    assert(!combine_server_pack_layers(local,local_icons,local_sounds,{low},result)&&result.patch.tiles[0].after[0]==10);
    puts("Bounded pack worker CPU merger priority, exact base, removal and transactional budget PASS");
}
