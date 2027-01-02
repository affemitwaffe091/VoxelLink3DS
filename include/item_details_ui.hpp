#pragma once
#include "gameplay_ui.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace mc {
inline HudRect inventory_detail_button(const InventoryView& v){
    const bool craft=!v.remote_menu&&v.crafting_preview,station=v.station!=Workstation::none;
    return {9,v.chest_rows?208:craft||station?198:169,66,18};
}
struct ItemDetailsUi {
    using RegistryName=bool(*)(void*,const char*,uint32_t,std::string&);
    using ItemName=std::string(*)(const ItemStack&);
    static constexpr size_t page=19,cap=256;
    bool visible=false,predicted=false,from_cursor=false;
    uint64_t connection=0,world=0;int32_t window=-1;
    ItemStack item{};uint32_t maximum=0;
    std::string title;std::vector<std::string> lines;size_t scroll=0;
    void close(){*this={};}
    bool valid(uint64_t conn,uint64_t dim,bool inventory,int32_t id)const{return visible&&conn==connection&&dim==world&&inventory&&id==window;}
    void move(int delta){scroll=size_t(std::clamp(int(scroll)+delta,0,int(lines.size()>page?lines.size()-page:0)));}
    void line(std::string text){
        auto safe=ui_safe_line(text,1024);size_t pos=0;
        do{if(lines.size()>=cap)return;auto part=ui_prefix(std::string_view(safe).substr(pos),48);lines.emplace_back(part);pos+=part.size();}while(pos<safe.size());
    }
    bool open(const InventoryView& view,size_t focus,uint64_t conn,uint64_t dim,int32_t id,const ControlLayout& layout,ItemName naming,RegistryName registry,void* context){
        // Initial admitted world generation is 0; connection is the validity sentinel.
        if(!conn||!naming)return false;
        const UiCell* cell=focus<view.count&&focus<view.cells.size()?&view.cells[focus]:nullptr;
        if(!cell||!cell->known||cell->item.count<=0){if(!view.cursor_known||view.cursor.count<=0)return false;cell=nullptr;}
        close();visible=true;connection=conn;world=dim;window=id;from_cursor=!cell;
        item=cell?cell->item:view.cursor;predicted=cell?cell->predicted:view.cursor_predicted;maximum=cell?cell->durability_max:view.cursor_durability_max;
        title=naming(item);const auto tr=[&](const char* en,const char* de){return layout.tr(en,de);};
        const auto named=[&](const char* category,uint32_t value){std::string name;if(registry&&registry(context,category,value,name)&&!name.empty())return name;return "#"+std::to_string(value);};
        line(from_cursor?tr("Cursor item snapshot","Mauszeiger-Item Momentaufnahme"):tr("Selected item snapshot","Gewähltes Item Momentaufnahme"));
        if(predicted)line(tr("Projected; server can correct","Vorläufig; Server kann korrigieren"));
        line(naming({item.item,1,true})+" x"+std::to_string(item.count));
        if(item.custom_name_length)line(tr("Custom name: ","Eigener Name: ")+title);
        if(item.component_flags&1)line(tr("Stack limit: ","Stapelgröße: ")+std::to_string(item.max_stack_size));
        if(maximum&&item.damage<=maximum)line(tr("Durability: ","Haltbarkeit: ")+std::to_string(maximum-item.damage)+"/"+std::to_string(maximum));
        if(item.component_flags&8)line(tr("Unbreakable","Unzerstörbar"));
        if(item.extra_component_flags&2)line(tr("Repair cost: ","Reparaturkosten: ")+std::to_string(item.repair_cost));
        for(const auto& e:item.enchantments)line(tr("Enchantment: ","Verzauberung: ")+named("minecraft:enchantment",e.id)+" "+std::to_string(e.level));
        for(const auto& e:item.stored_enchantments)line(tr("Stored: ","Gespeichert: ")+named("minecraft:enchantment",e.id)+" "+std::to_string(e.level));
        if(item.potion_present){if(item.potion_base_present)line(tr("Potion: ","Trank: ")+named("minecraft:potion",item.potion_id));
            if(item.potion_color_present)line(tr("Custom potion RGB: ","Eigene Trankfarbe: ")+std::to_string(item.potion_color));}
        if(item.dyed_color_present)line(tr("Dye RGB: ","Farbwert: ")+std::to_string(item.dyed_color));
        if(item.trim_present){line(tr("Armor trim: ","Rüstungsbesatz: ")+named("minecraft:trim_pattern",item.trim_pattern));line(tr("Trim material: ","Besatzmaterial: ")+named("minecraft:trim_material",item.trim_material));}
        if(item.map_present)line(tr("Map #","Karte #")+std::to_string(item.map_id));
        if(item.map_post_present)line(tr("Map processing requested","Kartenverarbeitung angefordert"));
        if(item.banner_present)for(const auto& layer:item.banner_layers)line(tr("Pattern: ","Muster: ")+named("minecraft:banner_pattern",layer.pattern)+tr(" / dye #"," / Farbe #")+std::to_string(layer.dye));
        if(item.book){line(item.book->written?tr("Written book","Geschriebenes Buch"):tr("Writable book","Beschreibbares Buch"));if(!item.book->title.empty())line(tr("Title: ","Titel: ")+item.book->title);if(!item.book->author.empty())line(tr("Author: ","Autor: ")+item.book->author);line(std::to_string(item.book->pages.size())+tr(" pages observed"," Seiten empfangen"));}
        if(item.lodestone){line(tr("Lodestone target","Leitsteinziel"));if(item.lodestone->target_known){line(item.lodestone->dimension);line(std::to_string(item.lodestone->pos.x)+" / "+std::to_string(item.lodestone->pos.y)+" / "+std::to_string(item.lodestone->pos.z));}else line(tr("No target reported","Kein Ziel gemeldet"));}
        if(item.use_cooldown_present){line(tr("Cooldown: ","Abklingzeit: ")+std::to_string(item.use_cooldown_seconds)+"s");if(!item.use_cooldown_group.empty())line(item.use_cooldown_group);}
        if(!item.hashable())line(tr("Some components not fully supported","Einige Komponenten unvollständig"));
        if(lines.size()==cap)lines.back()=tr("Additional details omitted for size","Weitere Details aus Platzgründen gekürzt");
        return true;
    }
};
}
