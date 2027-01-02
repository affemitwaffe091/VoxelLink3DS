#pragma once
#include "gameplay_ui.hpp"
#include "map_data_779.hpp"
#include "map_visuals.hpp"
#include <memory>
#include <new>
namespace mc {
inline bool observed_map_id(const ItemStack& item,bool known,bool predicted,uint32_t& id){
    if(!known||predicted||item.count<=0||!item.map_present||item.map_id>0x7fffffffu)return false;
    id=item.map_id;return true;
}
inline bool inventory_map_id(const InventoryView& view,size_t focus,uint32_t& id){
    if(observed_map_id(view.cursor,view.cursor_known,view.cursor_predicted,id))return true;
    return focus<view.count&&focus<view.cells.size()&&observed_map_id(view.cells[focus].item,view.cells[focus].known,view.cells[focus].predicted,id);
}
struct MapPreviewUi {
    bool visible=false,inventory=false;
    uint64_t connection=0,world=0,revision=UINT64_MAX;
    uint32_t id=0;int32_t window=-1;
    size_t selected_marker=0;
    std::unique_ptr<MapVisualPixels> visual;
    void close(){*this={};}
    bool open(uint32_t map,uint64_t conn,uint64_t dim,bool from_inventory,int32_t container){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        if(!conn||map>0x7fffffffu)return false;
        close();visible=true;id=map;connection=conn;world=dim;inventory=from_inventory;window=container;return true;
    }
    bool valid(uint64_t conn,uint64_t dim,bool inventory_open,int32_t container)const{
        return visible&&conn==connection&&dim==world&&(!inventory||(inventory_open&&window==container));
    }
    bool refresh(const MapImage779* image){
        if(!image){const bool changed=bool(visual);visual.reset();revision=UINT64_MAX;selected_marker=0;return changed;}
        if(revision==image->revision&&visual)return false;
        if(!visual)visual.reset(new(std::nothrow) MapVisualPixels);
        if(visual)build_map_visual779(image->colors,image->known,*visual);
        revision=image->revision;selected_marker=std::min(selected_marker,image->decorations.empty()?size_t(0):image->decorations.size()-1);
        return true;
    }
    void move_marker(const MapImage779* image,int delta){
        if(!image||!image->decorations_known||image->decorations.empty())return;
        selected_marker=size_t(std::clamp(int(selected_marker)+delta,0,int(image->decorations.size())-1));
    }
};
}
