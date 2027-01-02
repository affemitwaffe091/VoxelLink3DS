#pragma once
#include "gameplay.hpp"
#include <algorithm>
#include <array>
namespace mc {
enum class WorkstationChoiceKind { none,beacon,loom,stonecut };
enum class WorkstationChoiceKey { none,up,down,left,right,accept,cancel,touch };
struct BeaconChoice {int32_t id,tier;const char* label;const char* german;};
inline constexpr std::array<BeaconChoice,5> beacon_choices{{
    {0,1,"Speed","Schnelligkeit"},{2,1,"Haste","Eile"},{10,2,"Resistance","Resistenz"},
    {7,2,"Jump Boost","Sprungkraft"},{4,3,"Strength","Stärke"}
}};
// Option menus expose actual observed server properties and registry order.
// Choosing a row only changes this local presentation. Explicit confirmation
// submits one approved packet through Gameplay, never consumes payment or
// synthesizes a crafted result.
struct WorkstationChoiceUi {
    static constexpr size_t loom_page_size=6,loom_cap=4096;
    WorkstationChoiceKind kind=WorkstationChoiceKind::none;
    bool visible=false,submitted=false;
    uint64_t connection=0,world=0;int32_t window=-1;
    int32_t beacon_level=0,beacon_primary=-1,beacon_secondary=-1;
    bool beacon_known=false;
    std::vector<uint32_t> loom_rows;
    size_t loom_selected=0;
    static constexpr size_t stonecut_page_size=10,stonecut_cap=512;
    std::vector<ItemStack> stonecut_rows;
    size_t stonecut_selected=0;
    int32_t stonecut_state=-1;
    uint32_t stonecut_input=0;
    int32_t stonecut_count=0;
    std::string note;
    void close(){visible=false;kind=WorkstationChoiceKind::none;}
    static bool primary_known(int32_t id,int32_t level){
        return std::any_of(beacon_choices.begin(),beacon_choices.end(),[&](const auto& c){return c.id==id&&level>=c.tier;});
    }
    void refresh_beacon(const Gameplay& game){
        int32_t primary=-1,secondary=-1,level=0;
        beacon_known=game.beacon_state(level,primary,secondary);
        beacon_level=beacon_known?std::clamp(int(level),0,4):0;
        if(!primary_known(beacon_primary,beacon_level))beacon_primary=-1;
        if(beacon_level<4||(beacon_secondary!=beacon_primary&&beacon_secondary!=9))beacon_secondary=-1;
    }
    bool refresh_loom(const Gameplay& game){
        std::vector<uint32_t> rows;
        if(!game.loom_options(rows)||rows.size()>loom_cap)rows.clear();
        if(rows!=loom_rows){loom_rows=std::move(rows);loom_selected=0;note="Patterns changed; review selection";return true;}
        return false;
    }
    bool refresh_stonecut(const Gameplay& game,bool force=false){
        const auto count=game.stonecut_option_count();
        const auto input=game.container_known()&&game.slot_count()?game.slots()[0]:ItemStack{};
        if(!force&&count==stonecut_rows.size()&&stonecut_state==game.container_state()&&input.item==stonecut_input&&input.count==stonecut_count)return false;
        std::vector<ItemStack> rows;
        if(count<=stonecut_cap){rows.reserve(count);for(size_t i=0;i<count;++i){ItemStack value;if(!game.stonecut_option(i,value)){rows.clear();break;}rows.push_back(value);}}
        bool changed=rows.size()!=stonecut_rows.size()||stonecut_input!=input.item||stonecut_count!=input.count;
        if(!changed)for(size_t i=0;i<rows.size();++i)if(rows[i].item!=stonecut_rows[i].item||rows[i].count!=stonecut_rows[i].count||rows[i].complete!=stonecut_rows[i].complete){changed=true;break;}
        stonecut_state=game.container_state();stonecut_input=input.item;stonecut_count=input.count;stonecut_rows=std::move(rows);
        if(changed){stonecut_selected=0;note="Recipes changed; review selection";}return changed;
    }
    size_t stonecut_base()const{return stonecut_selected/stonecut_page_size*stonecut_page_size;}
    void move_stonecut(int delta){if(!stonecut_rows.empty())stonecut_selected=size_t(std::clamp(int(stonecut_selected)+delta,0,int(stonecut_rows.size())-1));}
    bool open(const Gameplay& game,uint64_t conn,uint64_t dimension){
        if(!conn||(!game.beacon_container()&&!game.loom_container()&&!game.stonecutter_container()))return false;
        *this={};visible=true;connection=conn;world=dimension;window=game.container_id();
        kind=game.beacon_container()?WorkstationChoiceKind::beacon:game.loom_container()?WorkstationChoiceKind::loom:WorkstationChoiceKind::stonecut;
        if(kind==WorkstationChoiceKind::beacon){
            int32_t p=-1,s=-1,l=0;
            if(game.beacon_state(l,p,s)&&primary_known(p,l)){beacon_primary=p;beacon_secondary=s;}
            refresh_beacon(game);
        }else if(kind==WorkstationChoiceKind::loom){refresh_loom(game);note.clear();}
        else{refresh_stonecut(game,true);note.clear();}
        return true;
    }
    bool valid(const Gameplay& game,uint64_t conn,uint64_t dimension)const{
        return visible&&conn==connection&&dimension==world&&window==game.container_id()&&!game.dead()&&
            ((kind==WorkstationChoiceKind::beacon&&game.beacon_container())||(kind==WorkstationChoiceKind::loom&&game.loom_container())||(kind==WorkstationChoiceKind::stonecut&&game.stonecutter_container()));
    }
    void choose_beacon(size_t i){
        if(!beacon_known||i>=beacon_choices.size()||beacon_level<beacon_choices[i].tier)return;
        if(beacon_primary!=beacon_choices[i].id&&beacon_secondary==beacon_primary)beacon_secondary=-1;
        beacon_primary=beacon_choices[i].id;note.clear();
    }
    void choose_secondary(unsigned choice){
        if(choice==0){beacon_secondary=-1;return;}
        if(beacon_level==4&&beacon_primary>=0&&choice<=2)beacon_secondary=choice==1?beacon_primary:9;
    }
    bool beacon_can_submit(const Gameplay& game)const{
        return beacon_known&&primary_known(beacon_primary,beacon_level)&&game.beacon_payment_ready()&&game.beacon_effect_allowed(beacon_primary,beacon_secondary);
    }
    size_t loom_base()const{return loom_selected/loom_page_size*loom_page_size;}
    void move_loom(int delta){
        if(!loom_rows.empty())loom_selected=size_t(std::clamp(int(loom_selected)+delta,0,int(loom_rows.size())-1));
    }
    bool submit(Gameplay& game){
        if(kind==WorkstationChoiceKind::beacon){
            refresh_beacon(game);
            if(!beacon_can_submit(game)){note="Insert eligible payment and choose available effect";return false;}
            if(!game.request_beacon_effect(beacon_primary,beacon_secondary)){note="Beacon request refused";return false;}
        }else if(kind==WorkstationChoiceKind::loom){
            if(refresh_loom(game)||loom_selected>=loom_rows.size()){note="Pattern list changed or unavailable";return false;}
            if(!game.request_loom_pattern(loom_selected)){note="Pattern request refused";return false;}
        }else if(kind==WorkstationChoiceKind::stonecut){
            // Re-read exactly the selected output and ingredient, including if
            // the recipe catalog has changed without a menu-state revision.
            if(refresh_stonecut(game,true)||stonecut_selected>=stonecut_rows.size()){note="Recipes changed; review selection";return false;}
            if(game.cursor().count||!game.request_stonecut_option(stonecut_selected)){note="Stonecutter request refused";return false;}
        }else return false;
        submitted=true;close();return true;
    }
    void input(Gameplay& game,WorkstationChoiceKey key,int x=-1,int y=-1){
        if(!visible)return;
        if(key==WorkstationChoiceKey::cancel||(key==WorkstationChoiceKey::touch&&y>=208&&x<154)){close();return;}
        if(kind==WorkstationChoiceKind::beacon){
            refresh_beacon(game);
            if(key==WorkstationChoiceKey::accept||(key==WorkstationChoiceKey::touch&&y>=208&&x>=154)){submit(game);return;}
            if(key==WorkstationChoiceKey::touch){
                if(y>=40&&y<130)choose_beacon(size_t((y-40)/30*2+(x>=160)));
                else if(y>=140&&y<175)choose_secondary(unsigned(std::clamp(x/107,0,2)));
            }else if(key==WorkstationChoiceKey::up||key==WorkstationChoiceKey::down){
                int pos=key==WorkstationChoiceKey::down?-1:int(beacon_choices.size());
                for(size_t i=0;i<beacon_choices.size();++i)if(beacon_choices[i].id==beacon_primary)pos=int(i);
                const int delta=key==WorkstationChoiceKey::down?1:-1;
                for(int i=pos+delta;i>=0&&i<int(beacon_choices.size());i+=delta)if(beacon_level>=beacon_choices[size_t(i)].tier){choose_beacon(size_t(i));break;}
            }else if(key==WorkstationChoiceKey::left||key==WorkstationChoiceKey::right){
                const unsigned current=beacon_secondary<0?0:beacon_secondary==beacon_primary?1:2;
                choose_secondary((current+(key==WorkstationChoiceKey::right?1:2))%3);
            }
        }else if(kind==WorkstationChoiceKind::loom){
            const bool changed=refresh_loom(game);
            if(key==WorkstationChoiceKey::accept||(key==WorkstationChoiceKey::touch&&y>=208&&x>=154)){if(!changed)submit(game);return;}
            if(key==WorkstationChoiceKey::up)move_loom(-1);
            else if(key==WorkstationChoiceKey::down)move_loom(1);
            else if(key==WorkstationChoiceKey::left)move_loom(-int(loom_page_size));
            else if(key==WorkstationChoiceKey::right)move_loom(int(loom_page_size));
            else if(key==WorkstationChoiceKey::touch){
                if(y>=32&&y<176){
                    const size_t row=loom_base()+size_t(y-32)/24;
                    if(row<loom_rows.size()){loom_selected=row;note.clear();}
                }else if(y>=178&&y<204)move_loom(x<160?-int(loom_page_size):int(loom_page_size));
            }
        }else if(kind==WorkstationChoiceKind::stonecut){
            const bool changed=refresh_stonecut(game);
            if(key==WorkstationChoiceKey::accept||(key==WorkstationChoiceKey::touch&&y>=208&&x>=154)){if(!changed)submit(game);return;}
            if(key==WorkstationChoiceKey::up)move_stonecut(-2);
            else if(key==WorkstationChoiceKey::down)move_stonecut(2);
            else if(key==WorkstationChoiceKey::left)move_stonecut(-1);
            else if(key==WorkstationChoiceKey::right)move_stonecut(1);
            else if(key==WorkstationChoiceKey::touch){
                if(y>=32&&y<177){
                    const size_t row=stonecut_base()+size_t(y-32)/29*2+size_t(x>=160);
                    if(row<stonecut_rows.size()){stonecut_selected=row;note.clear();}
                }else if(y>=178&&y<204)move_stonecut(x<160?-int(stonecut_page_size):int(stonecut_page_size));
            }
        }
    }
};
}
