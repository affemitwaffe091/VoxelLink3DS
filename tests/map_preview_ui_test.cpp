#include "map_preview_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    ItemStack item{20,1,false};item.map_present=true;item.map_id=17;uint32_t id=0;
    assert(!observed_map_id(item,true,true,id)&&observed_map_id(item,true,false,id)&&id==17);
    MapPreviewUi ui;assert(!ui.open(id,0,0,true,0));assert(ui.open(id,3,0,true,0)&&ui.valid(3,0,true,0)&&!ui.valid(3,1,true,0)&&!ui.valid(4,0,true,0));
    assert(!ui.refresh(nullptr)&&!ui.visual);
    MapImage779 image;image.revision=1;image.colors[0]=4;image.known.set(0);image.decorations_known=true;image.decorations={{1,0,0,1,"Neutral"},{2,10,10,3,"Other"}};
    assert(ui.refresh(&image)&&ui.visual&&ui.visual->known.count()==1&&!ui.refresh(&image));
    ui.move_marker(&image,1);assert(ui.selected_marker==1);
    image.revision=2;image.decorations.clear();assert(ui.refresh(&image)&&ui.selected_marker==0);
    assert(ui.refresh(nullptr)&&!ui.visual);ui.close();assert(!ui.visible);
    puts("Map viewer exact known stack ID, observed revision pixels and markers, stale world refusal PASS");
}
