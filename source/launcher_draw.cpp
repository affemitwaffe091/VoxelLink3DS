#include "multiplayer_panel.hpp"
#include "native_module_preference_panel.hpp"
#include "native_status_overlay.hpp"
#include "held_item_shortcut.hpp"
#include "map_art_bridge.hpp"
#include "death_notice_ui.hpp"
#include "launcher.hpp"
#include "player_status_ui.hpp"
#include "item_details_ui.hpp"
#include "sleep_ui.hpp"
#include "ui_text.hpp"
#include "gui_sprite_catalog.hpp"
#include "ui_sprite_blit.hpp"
#include <algorithm>
#include <cstdlib>
#include <string_view>

namespace mc {
namespace {
using Color=uint32_t;
const BitmapFontCatalog* ui_font=nullptr;
GuiSpriteCatalog* ui_gui=nullptr;
const MapArtCatalog* ui_map_art=nullptr;
constexpr Color sky=0x9fe5fc, white=0xf5f9fa, ink=0x13181e, bg=0x191f25, tile=0x303a44,
    edge=0x45535d, muted=0xb6c4ce, lime=0xb6fa73, green=0x357d28, gold=0xffd686;
Color mix(Color a,Color b,int weight){
    Color out=0;
    for(int s:{0,8,16})out|=(((a>>s&255)*(256-weight)+(b>>s&255)*weight)>>8)<<s;
    return out;
}
// Five columns per glyph, LSB at the top. Identical pixels on device and host.
const uint8_t* glyph(char32_t c){
    static constexpr uint8_t capitals[][5]={
        {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
        {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
        {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
        {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
        {63,64,64,64,63},{15,48,64,48,15},{127,32,24,32,127},{99,20,8,20,99},
        {3,4,120,4,3},{97,81,73,69,67}};
    static constexpr uint8_t lower[][5]={
        {32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,32},{56,68,68,72,127},
        {56,84,84,84,24},{8,126,9,1,2},{8,84,84,84,60},{127,8,4,4,120},
        {0,68,125,64,0},{32,64,68,61,0},{127,16,40,68,0},{0,65,127,64,0},
        {124,4,56,4,120},{124,8,4,4,120},{56,68,68,68,56},{124,20,20,20,8},
        {8,20,20,20,124},{124,8,4,4,8},{72,84,84,84,32},{4,63,68,64,32},
        {60,64,64,32,124},{28,32,64,32,28},{60,64,48,64,60},{68,40,16,40,68},
        {12,80,80,80,60},{68,100,84,76,68}};
    static constexpr uint8_t other[][5]={
        {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
        {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
        {54,73,73,73,54},{38,73,73,73,62},{0,0,0,0,0},{8,8,8,8,8},
        {8,8,62,8,8},{0,96,96,0,0},{0,54,54,0,0},{32,16,8,4,2},
        {8,20,34,65,0},{0,65,34,20,8},{0,127,65,65,0},{0,65,65,127,0},
        {64,64,64,64,64},{0,0,95,0,0},{2,1,81,9,6},{0,28,34,65,0},
        {0,65,34,28,0},{0,64,48,0,0},{99,19,8,100,99},{0,0,127,0,0}};
    // Additional printable ASCII for chat/commands and the symbol keyboard.
    static constexpr uint8_t symbols[][5]={
      {20,127,20,127,20},{36,42,127,42,18},{35,19,8,100,98},{54,73,86,32,80},
      {8,4,2,4,8},{8,42,28,42,8},{0,5,3,0,0},{0,7,0,7,0},
      {0,8,54,65,0},{0,65,54,8,0},{0,32,86,54,0},{2,4,8,16,32},
      {64,32,16,8,4},{20,20,20,20,20},{8,4,8,16,8},{62,65,93,85,30},
      {8,0,8,0,8}
    };
    // German localization without byte-by-byte rendering artifacts.
    static constexpr uint8_t umlauts[][5]={
      {124,19,18,19,124},{60,67,66,67,60},{62,65,64,65,62},
      {32,85,84,85,120},{56,69,68,69,56},{60,65,64,33,124},
      {126,9,73,73,54}
    };
    constexpr std::u32string_view umlaut_keys=U"ÄÖÜäöüß";
    auto accent=umlaut_keys.find(c);if(accent!=umlaut_keys.npos)return umlauts[accent];
    if(c>127)return other[22];
    constexpr std::string_view symbol_keys="#$%&^*'\"{};\\/=~@:";
    auto sym=symbol_keys.find(char(c));
    if(sym!=symbol_keys.npos&&c!='%'&&c!=':'&&c!='/')return symbols[sym];
    if(c>='A'&&c<='Z')return capitals[c-'A'];
    if(c>='a'&&c<='z')return lower[c-'a'];
    auto i=std::string_view("0123456789 -+.:/<>[]_!?(),%|").find(char(c));
    return other[i==std::string_view::npos?22:i];
}
struct Canvas{
    uint8_t* top;
    uint16_t* bottom;
    void box(int x,int y,int w,int h,Color c)const{
        const int right=std::min(top?400:320,x+w),end=std::min(240,y+h);
        const uint16_t packed=uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));
        for(int i=std::max(0,x);i<right;i++)for(int j=std::max(0,y);j<end;j++){
            const int n=i*240+239-j;
            if(top){top[3*n]=uint8_t(c);top[3*n+1]=uint8_t(c>>8);top[3*n+2]=uint8_t(c>>16);}
            else bottom[n]=packed;
        }
    }
    bool sprite(std::string_view key,int x,int y,int w,int h)const{
        if(!ui_gui||!bottom||top)return false;
        const auto* image=ui_gui->lookup(key);
        return image&&blit_ui_sprite565(image->rgba.data(),image->rgba.size(),image->width,image->height,bottom,320*240,x,y,w,h);
    }
    void text(int x,int y,std::string_view s,Color c=white,int scale=1,int pad=0)const{
        for(size_t pos=0;pos<s.size();){
            const auto cp=ui_next(s,pos);
            // Preserve fixed original layout. Unknown non-Latin glyphs use
            // a bounded owner-imported bitmap fitted into the same cell.
            const auto* imported=cp>127&&std::u32string_view(U"ÄÖÜäöüß").find(cp)==std::u32string_view::npos&&ui_font?ui_font->lookup(uint32_t(cp)):nullptr;
            if(imported&&imported->width&&imported->height){
                const int w=std::min<int>(5,imported->width),h=std::min<int>(7,imported->height);
                for(int i=0;i<w;++i)for(int j=0;j<h;++j)
                    if(imported->rows[size_t(j*imported->height/h)]&(1u<<(i*imported->width/w)))
                        box(x+i*scale-pad,y+(j+7-h)*scale-pad,scale+2*pad,scale+2*pad,c);
            }else{
                auto g=glyph(cp);
                for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(g[i]&(1<<j))
                    box(x+i*scale-pad,y+j*scale-pad,scale+2*pad,scale+2*pad,c);
            }
            x+=6*scale;
        }
    }
    void center(int x,int y,std::string_view s,Color c=white,int scale=1)const{
        text(x-(int(ui_length(s))*6-1)*scale/2,y,s,c,scale);
    }
    void button(int x,int y,int w,int h,std::string_view s,bool active=false,bool primary=false)const{
        const Color base=primary?green:tile;
        box(x,y,w,h,active?lime:0x0d1116);
        box(x+2,y+2,w-4,h-4,base);
        box(x+2,y+2,w-4,2,primary?0x67bd41:edge);
        box(x+2,y+h-6,w-4,4,primary?0x24581f:0x212933);
        const size_t limit=w>6?size_t((w-6)/6):0;
        center(x+w/2,y+h/2-4,ui_prefix(s,limit),active&&!primary?lime:white);
    }
};
const char* format_badge(ResourcePackFormatStatus status){
    switch(status){
    case ResourcePackFormatStatus::compatible:return "OK";
    case ResourcePackFormatStatus::incompatible:return "Diff";
    case ResourcePackFormatStatus::malformed:return "Bad";
    default:return "?";
    }
}
std::string format_description(const ResourcePackFormatReport& report,const ControlLayout& layout){
    switch(report.status){
    case ResourcePackFormatStatus::compatible:return layout.tr("Declared format: compatible","Deklariertes Format: kompatibel");
    case ResourcePackFormatStatus::incompatible:return layout.tr("Declared format differs; review needed","Format weicht ab; Prüfung nötig");
    case ResourcePackFormatStatus::malformed:return layout.tr("Malformed format declaration","Ungültige Formatangabe");
    default:return layout.tr("Resource format not specified","Ressourcenformat nicht angegeben");
    }
}
unsigned hash2(int a,int b){
    unsigned n=unsigned(a)*17839u+unsigned(b)*38947u;
    n^=n>>13;n*=0x85ebca6bu;return n^(n>>16);
}
void pine(Canvas c,int x,int y,int s,Color base){
    c.box(x-s,y-15*s,2*s,15*s,0x563e37);
    for(int i=0;i<4;i++){
        int r=(6-i)*s,h=y-(8+i*4)*s;
        c.box(x-r,h,2*r,5*s,base);
        c.box(x-r,h,r,4*s,mix(base,0xa0e551,62));
        c.box(x-r,h,2*r,s,mix(base,0xb4e156,95));
        for(int j=0;j<6;j++){
            unsigned n=hash2(j+i*6,x);
            c.box(x-r+int(n%(2*r/s))*s,h+int(n%4)*s,s,s,mix(base,0xcced68,int(n%92)));
        }
    }
    c.box(x-s,y-23*s,s*2,s*3,mix(base,0xc0e15c,110));
}
}
void set_ui_bitmap_font(const BitmapFontCatalog* font){ui_font=font;}
void set_ui_gui_sprites(GuiSpriteCatalog* sprites){ui_gui=sprites;}
void set_ui_map_art(const MapArtCatalog* art){ui_map_art=art;}
bool ui_can_render_scalar(char32_t cp){
    if(cp>=32&&cp<=126)return true;
    if(std::u32string_view(U"ÄÖÜäöüß").find(cp)!=std::u32string_view::npos)return true;
    const auto* glyph=ui_font?ui_font->lookup(uint32_t(cp)):nullptr;
    return glyph&&glyph->width&&glyph->height;
}
void launcher_landscape(uint8_t* upper,std::string_view version){
    Canvas c{upper,nullptr};
    for(int y=0;y<240;y++)c.box(0,y,400,1,y<150?mix(0x398bd0,0xffefb7,y*256/150):mix(0x6cc9ce,0x245b91,(y-150)*2));
    c.box(306,80,48,48,0xffeda2);c.box(311,85,38,38,0xffface);
    auto cloud=[&](int x,int y,int w){
        c.box(x,y,w,8,0xdaeaf0);c.box(x,y,w,5,0xfff8ea);
        c.box(x+w/4,y-6,w/2,8,0xfff8ea);c.box(x+w/2,y-10,w/6,6,0xfff8ea);
    };
    cloud(-21,24,84);cloud(273,12,71);cloud(335,67,89);cloud(11,83,92);cloud(102,102,45);
    for(int x=0;x<400;x+=6){
        int ridge=std::min({std::abs(x-72)*2/3,std::abs(x-265)*2/3+9,std::abs(x-366)/2+4});
        int t=92+ridge/5*5+int(hash2(x,2)%3)*4;
        c.box(x,t,6,153-t,x<72||(x>173&&x<265)||x>324?0x789bbb:0x6683a3);
        if(t<119)c.box(x,t,6,8+int(hash2(x,7)%4)*3,0xe9f7f6);
        int y=133+int(hash2(x/24,4)%5)*3;
        c.box(x,y,6,154-y,0x428895);
        c.box(x+1,y-int(hash2(x,0)%9),4,11,0x428895);
        c.box(x,154,6,3,0xa4ddd3);
    }
    for(int i=0;i<210;i++){
        auto n=hash2(i,28);int x=int(n%400),y=158+int((n>>10)%82);
        c.box(x,y,3+int(n%18),1+int(n%2),std::abs(x-295)<26?0xffefae:mix(0x469fc2,sky,int(n%144)));
    }
    // Terraces on both banks, with shaded cliff faces and grass caps.
    auto bank=[&](int x,int y,int w,int h,Color grass,Color rock){
        c.box(x,y,w,h,rock);
        for(int u=0;u<w;u+=6)for(int v=0;v<h;v+=5){
            unsigned n=hash2(x+u,y+v);
            c.box(x+u,y+v,std::min(w-u,6),std::min(h-v,5),mix(rock,0xe8c49c,int(n%44)));
        }
        c.box(x,y,w,9,grass);c.box(x,y+8,w,4,mix(grass,0x142a36,90));
        for(int u=0;u<w-5;u+=5){
            auto n=hash2(x+u,y);
            c.box(x+u,y+2,5,3,mix(grass,0xffdd66,int(n%80)));
            if(n%4==0)c.box(x+u,y-3,2,4,grass);
        }
    };
    bank(0,141,132,27,0x62a64a,0x5c5450);bank(98,155,83,17,0x89bd50,0x634d46);
    bank(308,145,92,28,0x81b44d,0x5b5550);bank(265,159,135,22,0x8bc34a,0x504449);
    pine(c,118,144,2,0x255e4c);pine(c,141,158,1,0x347457);pine(c,370,145,3,0x185044);
    pine(c,345,148,2,0x296a47);pine(c,317,161,1,0x3e754b);
    // Warm cabin, stepped roof and lit windows.
    c.box(47,116,55,31,0xb57640);c.box(47,116,19,31,0x785038);
    for(int j=1;j<=6;j++)c.box(47,116+4*j,55,1,0x7b4c37);
    c.box(89,96,7,17,0x634c48);
    for(int i=0;i<6;i++)c.box(41+i*4,116-i*4,67-i*8,5,i%2?0xa73f31:0xc85333);
    c.box(53,130,8,17,0x382e32);
    for(int x:{71,87}){c.box(x,127,11,11,0x462e2c);c.box(x+2,129,7,7,0xffdc75);c.box(x+5,129,1,7,0x884735);}
    bank(0,168,101,41,0x649e43,0x473d41);bank(0,187,136,54,0x86c544,0x684433);
    bank(0,211,167,35,0x6cab37,0x493638);bank(335,186,65,55,0x679e37,0x523c3e);
    bank(285,216,115,31,0x84b63e,0x3c3438);
    pine(c,12,176,4,0x144639);pine(c,39,190,2,0x1d553e);pine(c,389,192,4,0x123f38);
    for(int i=0;i<8;i++){
        int x=i<5?53+i*17:310+(i-5)*20,y=i<5?211:216;
        c.box(x,y-7,2,8,0x356728);c.box(x-2,y-10,6,5,i%2?0xffcc37:0xff6a45);
    }
    // Extruded original wordmark.
    for(int d=7;d>=0;--d)c.text(32,26+d,"VOXELLINK",0x152239,5,4);
    c.text(32,31,"VOXELLINK",0x667587,5,1);
    c.text(32,26,"VOXELLINK",0xdce6e9,5,1);
    c.text(32,25,"VOXELLINK",0xffffff,5);
    c.box(305,27,64,44,0x152239);c.box(308,30,58,33,0x347534);c.box(308,30,58,3,lime);
    c.center(337,37,"3DS",white,3);
    c.box(125,77,150,17,0x192d3d);c.center(200,82,"RESOURCES / "+ui_ellipsize(version,12),white);
}

namespace {
void cube(Canvas c,int x,int y,int s,Color top=0x94d749){
    c.box(x,y+3*s,10*s,6*s,0x684235);
    c.box(x,y+3*s,5*s,6*s,0x9c6646);
    c.box(x+s,y+6*s,2*s,s,0xb88255);
    c.box(x+6*s,y+5*s,s,2*s,0x855640);
    c.box(x,y+s,s*10,s*3,mix(top,ink,65));
    c.box(x,y+s,s*5,s*4,mix(top,ink,30));
    c.box(x+2*s,y,s*6,s*3,top);c.box(x+s,y+s,s*8,s,top);
    c.box(x+2*s,y,s*2,s,mix(top,white,90));
}
std::string cut(std::string s,size_t width){return ui_ellipsize(s,width);}
std::string endpoint(const ServerProfile& p){
    return endpoint_text(p.endpoint);
}
void title(Canvas c,std::string_view s,bool german){
    c.box(0,0,320,34,ink);c.button(8,5,58,25,german?"B Zurück":"B Back");c.text(79,10,s,white,ui_length(s)>19?1:2);
}
void guide(Canvas c,int y,const InputProfile& input){
    const bool swap=input.swap_jump_sneak;
    const char* pairs[][2]={{"Circle / C Stick","Move / Look"},{"L / R","Previous / next slot"},
        {"ZL / ZR","Use or place / Attack"},{"B / A",swap?"Sneak / Jump":"Jump / Sneak"},
        {"X / Y","Inventory / Crafting"},{"Down / Right","Drop one / Local chat"},
        {"Double forward","Sprint"},{"D-pad Up","View / +Use offhand"},{"START","Game menu"}};
    const char* labels_de[]={"Laufen / Kamera","Vorheriger / nächster Platz","Nutzen / Angreifen",swap?"Ducken / Springen":"Springen / Ducken","Inventar / Herstellen","Fallenlassen / Chat","Sprint","Ansicht / +Nutzen Nebenhand","Spielmenü"};
    for(int r=0;r<9;r++){
        c.box(10,y+r*21,300,20,r%2?bg:tile);
        std::string keys=pairs[r][0];
        auto key=[&](unsigned action){return std::string(button_names[input.layout.bindings[action]]);};
        switch(r){case 1:keys=key(8)+" / "+key(7);break;case 2:keys=key(11)+" / "+key(12);break;
        case 3:keys=key(1)+" / "+key(0);break;case 4:keys=key(9)+" / "+key(10);break;
        case 5:keys=key(6)+" / "+key(3);break;case 6:keys=key(4)+input.layout.tr(" / Double tap"," / Doppelt");break;case 7:keys=key(5)+"/+"+key(11);break;}
        c.text(18,y+6+r*21,cut(keys,20),lime);
        c.text(142,y+6+r*21,input.layout.german?labels_de[r]:pairs[r][1]);
    }
}
}
void Launcher::draw(uint16_t* lower)const{
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    const auto& language=controls.input.layout;
    auto tr=[&](const char* en,const char* de){return language.tr(en,de);};
    auto heading=[&](std::string_view text){title(c,text,language.german);};
    using P=LaunchPage;
    switch(page){
    case P::home:{
        c.box(10,7,300,34,ink);
        c.box(17,12,24,24,0x485668);c.box(25,16,8,8,white);c.box(21,26,16,6,white);
        c.text(50,13,signed_in&&!player_name.empty()?cut(player_name,27):tr("Local player","Lokaler Spieler"),white);
        c.text(50,26,signed_in?tr("Java account ready","Java Konto bereit"):restoring?tr("Restoring account...","Konto wiederherstellen..."):failed?tr("Sign-in failed","Anmeldung fehlgeschlagen"):tr("Signed out","Abgemeldet"),failed?gold:muted);
        c.text(227,20,tr("ZL  ACCOUNT >","ZL  KONTO >"),lime);
        c.button(10,49,300,62,"",focus==0,true);
        cube(c,28,65,3);
        c.center(162,61,resumed?tr("RESUME","WEITER"):tr("PLAY","SPIELEN"),white,3);
        c.center(162,89,cut(resumed?std::string(tr("Resume local sandbox / ","Lokale Welt / "))+instance_names[active_instance]:controls.fabric.enabled&&!fabric_playable?std::string(tr("Fabric setup / ","Fabric Einrichtung / "))+controls.fabric.target_game:!signed_in?tr("Sign in to play online","Anmelden und online spielen"):catalog_checking?tr("Checking game files","Spieldateien prüfen"):!catalog_present?tr("Set up game resources","Spielressourcen einrichten"):std::string(tr("Multiplayer / ","Mehrspieler / "))+instance_names[active_instance],46),0xe5ffcb);
        for(int i=0;i<6;i++)c.box(277+2*i,68+i*2,2,22-i*4,white);
        c.button(10,119,194,39,"",focus==1);
        for(int i=0;i<3;i++){c.box(20,128+i*7,19,5,muted);c.box(34,129+i*7,3,3,ink);}
        c.text(49,127,resumed?tr("SERVERS","SERVER"):tr("SANDBOX","SANDBOX"),white,2);
        c.text(50,145,resumed?tr("Join multiplayer","Mehrspieler starten"):tr("Small local world","Kleine lokale Welt"),muted);
        c.button(210,119,50,39,tr("Slots","Profile"),focus==4);
        c.button(260,119,50,39,tr("Mods","Mods"),focus==6);
        c.button(10,166,146,38,tr("Y  Settings","Y Einstellungen"),focus==2);
        c.button(164,166,146,38,tr("Resources","Ressourcen"),focus==5);
        c.box(0,213,320,27,ink);
        if(notice.empty()&&interrupted_previous_session)c.text(8,223,tr("Last session interrupted","Letzte Sitzung unterbrochen"),gold);
        else if(notice.empty())c.text(8,223,tr("X Servers / START Exit","X Server / START Ende"),muted);
        else c.text(8,223,cut(notice,38),gold);
        c.button(244,214,72,26,tr("Exit","Beenden"));
        break;
    }
    case P::servers:{
        heading(tr("SERVERS","SERVER"));
        const auto n=servers.entries().size(),base=selected/3*3;
        if(!n){
            cube(c,150,52,2);
            c.center(160,83,"No servers yet",white,2);
            c.center(160,110,"Add a Java server by name or IP.",muted);
        }
        for(size_t i=base;i<std::min(n,base+3);i++){
            int y=37+37*int(i-base);
            const auto& p=servers.entries()[i];
            bool chosen=i==selected;
            c.box(10,y,300,35,chosen?0x304736:tile);
            if(chosen)c.box(10,y,3,35,lime);
            auto saved=server_checks.find(p.id);
            if(saved!=server_checks.end()&&saved->second.endpoint==endpoint(p)&&saved->second.icon_known){
                auto& icon=saved->second.icon;
                const Color background=chosen?0x304736:tile;
                for(int iy=0;iy<16;++iy)for(int ix=0;ix<16;++ix){
                    const size_t px=size_t(iy*16+ix)*4;
                    const Color color=(Color(icon[px])<<16)|(Color(icon[px+1])<<8)|icon[px+2];
                    c.box(21+ix,y+9+iy,1,1,mix(background,color,icon[px+3]));
                }
            }else cube(c,20,y+8,2,p.purpose==ServerPurpose::fixture?gold:lime);
            c.text(50,y+7,cut(server_display_name(p),24),chosen?lime:white);
            c.text(50,y+20,cut(endpoint(p),27),muted);
            if(server_probe_busy&&server_probe_id==p.id)c.text(218,y+7,tr("Checking","Prüfen"),gold);
            else{
                auto check=server_checks.find(p.id);
                if(check!=server_checks.end()&&check->second.endpoint==endpoint(p)){
                    if(check->second.ok){
                        const auto& status=check->second.status;
                        const bool known=status.online>=0&&status.max_players>=0;
                        c.text(218,y+7,known?cut(std::to_string(status.online)+"/"+std::to_string(status.max_players),15):"Players ?",lime);
                        c.text(218,y+20,check->second.latency>=0?std::to_string(check->second.latency)+" ms":"Ping ?",muted);
                        c.text(50,y+7,cut(server_display_name(p),24),chosen?lime:white);
                    }else c.text(218,y+7,tr("Unavailable","Nicht bereit"),gold);
                }else c.text(239,y+7,p.edition!=ServerEdition::java?"Bedrock":p.purpose==ServerPurpose::fixture?"Fixture":p.assume_vanilla_779?"Vanilla":"Java",gold);
            }
        }
        if(n>3){
            c.button(10,150,62,28,"< Prev");c.button(248,150,62,28,"Next >");
            }
        if(n){c.button(75,150,106,28,server_probe_busy?tr("Cancel check","Abbrechen"):tr("SELECT Status","SELECT Status"));c.button(184,150,61,28,tr("Y Details","Y Details"));}
        else c.center(160,160,signed_in?tr("Ready for Java servers","Bereit für Java Server"):tr("ZL Sign in for online play","ZL Online anmelden"),muted);
        c.button(10,187,78,35,"X Add");c.button(94,187,80,35,"R Edit");
        c.button(180,187,130,35,signed_in||(current()&&current()->purpose==ServerPurpose::fixture)?"A Connect":"A Check status",false,n>0);
        c.center(160,227,cut(notice,50),gold);
        break;
    }
    case P::server_details:{
        heading(tr("SERVER DETAILS","SERVERDETAILS"));
        const auto* server=current();const auto* check=current_server_check();
        if(!server){c.center(160,105,tr("Saved server missing","Gespeicherter Server fehlt"),gold);break;}
        c.text(12,40,cut(server_display_name(*server),47),white);
        c.text(12,52,cut(endpoint(*server),47),muted);
        if(check&&check->ok){
            const auto& actual=check->status;const auto capability=version_capability(actual.protocol>0?uint32_t(actual.protocol):0);
            c.text(12,65,cut(tr("Reports: ","Meldet: ")+actual.version_name+" ("+std::to_string(actual.protocol)+")",48),white);
            const bool known=actual.online>=0&&actual.max_players>=0;
            c.text(12,77,known?tr("Players ","Spieler ")+std::to_string(actual.online)+"/"+std::to_string(actual.max_players):tr("Player count unavailable","Spielerzahl unbekannt"),lime);
            c.text(193,77,check->latency>=0?std::to_string(check->latency)+" ms":tr("Ping unavailable","Ping unbekannt"),muted);
            c.text(12,89,capability.playable()?tr("Compatible adapter; admission not tested","Kompatibler Adapter; Beitritt ungeprüft"):capability.adapter_state==AdapterState::partial?tr("Partial adapter; not playable","Teiladapter; nicht spielbar"):tr("Unsupported reported protocol","Gemeldetes Protokoll nicht unterstützt"),capability.playable()?lime:gold);
            const auto lines=server_description_lines();const auto offset=std::min(server_detail_offset,lines.size()>6?lines.size()-6:0);
            if(lines.empty())c.center(160,133,tr("No server description received","Keine Serverbeschreibung erhalten"),muted);
            else for(size_t i=offset;i<std::min(lines.size(),offset+6);++i)c.text(12,104+int(i-offset)*10,lines[i],white);
            if(lines.size()>6){c.button(10,166,146,25,tr("< Earlier","< Zurück"),false,offset>0);c.button(164,166,146,25,tr("More >","Weiter >"),false,offset+6<lines.size());}
        }else c.center(160,120,server_probe_busy?tr("Checking server status...","Prüfe Serverstatus..."):check?tr("Last status check failed","Letzte Serverprüfung fehlgeschlagen"):tr("Request status to see server details","Status abrufen für Serverdetails"),gold);
        c.button(10,195,146,38,server_probe_busy?tr("Cancel check","Abbrechen"):tr("SELECT Refresh","SELECT Aktualisieren"),false,server->edition==ServerEdition::java);
        c.button(164,195,146,38,signed_in||server->purpose==ServerPurpose::fixture?tr("A Connect","A Verbinden"):tr("A Check status","A Status prüfen"),false,server->edition==ServerEdition::java);break;
    }
    case P::editor:{
        heading(tr("EDIT SERVER","SERVER ÄNDERN"));
        auto& p=editor.draft();
        c.button(10,36,300,36,"");
        c.text(20,42,tr("A Server address","A Serveradresse"),lime);
        c.text(20,57,editor.ready()?cut(endpoint(p),46):tr("Enter a host and optional port","Hostname und optionaler Port"));
        c.button(10,76,218,30,"");
        c.text(17,79,tr("SELECT Display name","SELECT Anzeigename"),lime);
        c.text(17,92,p.display_name.empty()?tr("Automatic (hostname)","Automatisch (Hostname)"):cut(p.display_name,29));
        c.button(232,76,78,30,tr("Auto","Auto"));
        c.button(10,111,300,28,p.assume_vanilla_779?tr("X Standard Java world data (26.4.x)","X Standard Java Weltdaten (26.4.x)"):tr("X Unknown/custom world data","X Unbekannte/eigene Weltdaten"));
        c.text(15,145,tr("Only select standard for a known unmodified world.","Nur bei bekannter unveränderter Welt."),muted);
        if(servers.find(p.id))c.button(10,157,300,27,"R  Remove saved server");
        else c.center(160,171,notice.empty()?cut(p.id,40):cut(notice,46),gold);
        c.button(10,189,300,38,"Y  Save server",false,editor.ready());
        break;
    }
    case P::fabric_profile:{
        heading(tr("FABRIC PROFILE","FABRIC-PROFIL"));
        const auto& d=fabric_editor.draft;
        auto row=[&](int y,std::string_view label,std::string_view value,bool selected=false){c.box(10,y,300,26,selected?0x304736:tile);c.text(17,y+5,label,lime);c.text(17,y+16,cut(std::string(value),45),white);};
        row(34,tr("Mode / SELECT","Modus / SELECT"),d.enabled?tr("Fabric native preparation","Native Fabric-Vorbereitung"):tr("Vanilla profile","Vanilla-Profil"),focus==0);
        row(63,tr("Target game","Zielversion"),d.target_game.empty()?tr("Select a target","Ziel wählen"):d.target_game,focus==1);
        row(92,tr("Fabric Loader metadata","Fabric Loader Metadaten"),d.loader_version.empty()?tr("Select matching loader","Passenden Loader wählen"):d.loader_version,focus==2);
        row(121,tr("Fabric API archive","Fabric API Archiv"),d.api_version.empty()?tr("Select matching API","Passende API wählen"):d.api_version,focus==3);
        row(150,tr("Compiled native modules","Kompilierte native Module"),std::to_string(d.modules.size())+tr(" / 8 selected"," / 8 gewählt"),focus==4);
        c.center(160,179,cut(notice.empty()?d.enabled?tr("Preparation only; no Java runtime","Nur Vorbereitung; keine Java-Laufzeit"):tr("Vanilla remains active","Vanilla bleibt aktiv"):notice,49),gold);
        c.button(10,194,146,34,tr("Y Save profile","Y Profil speichern"),false,fabric_editor.can_save());
        c.button(164,194,146,34,tr("X Diagnostics","X Diagnose"));break;
    }
    case P::fabric_target:case P::fabric_loader:case P::fabric_api:case P::fabric_modules:{
        const bool target=page==P::fabric_target,loader=page==P::fabric_loader,api=page==P::fabric_api,modules_page=page==P::fabric_modules;
        heading(target?tr("FABRIC TARGET","FABRIC-ZIEL"):loader?tr("LOADER VERSIONS","LOADER-VERSIONEN"):api?tr("FABRIC API","FABRIC API"):tr("NATIVE MODULES","NATIVE MODULE"));
        if(loader||api)c.button(232,5,80,25,fabric_stable_only?tr("X Stable","X Stabil"):tr("X All","X Alle"));
        if(modules_page)c.button(232,5,80,25,tr("Keys","Tasten"));
        const bool busy=(loader&&fabric_loader_busy)||(api&&fabric_api_busy);
        if(busy){c.center(160,91,tr("Fetching verified public metadata...","Geprüfte öffentliche Metadaten..."),lime);c.center(160,108,tr("No Java runtime is downloaded.","Keine Java-Laufzeit wird geladen."),muted);c.button(10,194,300,34,tr("B Cancel","B Abbrechen"));break;}
        const auto targets=fabric_targets();const auto loaders=visible_fabric_loaders();const auto apis=visible_fabric_apis();const auto module_rows=fabric_module_rows();
        const size_t total=target?targets.size():loader?loaders.size():api?apis.size():module_rows.size();const size_t base=total?std::min(fabric_selected,total-1)/5*5:0;
        const auto& d=fabric_editor.draft;
        auto support=[&](NativeUiSupport state){switch(state){case NativeUiSupport::native_ready:return tr("Native module ready","Natives Modul bereit");case NativeUiSupport::partial:return tr("Partial native","Teilweise nativ");case NativeUiSupport::resource_only:return tr("Resource only","Nur Ressourcen");case NativeUiSupport::server_side:return tr("Server-side compatible","Serverseitig kompatibel");case NativeUiSupport::archive_only:return tr("Archive only","Nur Archiv");default:return tr("Unsupported/missing","Nicht unterstützt/fehlt");}};
        for(size_t i=base;i<std::min(total,base+5);++i){
            const int y=36+25*int(i-base);const bool selected=i==fabric_selected;std::string value,detail;bool chosen=false,eligible=true;
            if(target){value=targets[i];detail=tr("Compatibility target, not playable claim","Kompatibilitätsziel, keine Spielzusage");chosen=value==d.target_game;}
            else if(loader){const auto& item=fabric_loaders[loaders[i]];value=item.version;detail=item.stable?tr("Stable official metadata","Stabile offizielle Metadaten"):tr("Preview official metadata","Offizielle Vorschau");chosen=value==d.loader_version;}
            else if(api){const auto& item=fabric_apis[apis[i]];value=item.file.title;detail=std::to_string(item.file.size/1024)+" KiB / "+tr("verified listing","geprüfte Liste");chosen=value==d.api_version;}
            else if(modules_page){const auto& item=module_rows[i];value=item.label;detail=support(item.support);chosen=fabric_editor.selected(item.id);eligible=item.eligible||chosen;}
            c.box(10,y,300,24,selected?0x304736:tile);if(chosen)c.box(10,y,3,24,lime);
            c.text(18,y+4,cut(value,43),eligible?white:muted);c.text(18,y+15,cut(detail,46),eligible?lime:gold);
            if(chosen)c.text(283,y+4,"*",lime);
        }
        if(!total)c.center(160,93,modules_page?tr("No matching compiled native modules","Keine passenden nativen Module"):tr("Refresh matching metadata first","Passende Metadaten zuerst abrufen"),gold);
        c.center(160,166,total?std::to_string(std::min(base+1,total))+"-"+std::to_string(std::min(base+5,total))+" / "+std::to_string(total):"0 / 0",muted);
        c.center(160,179,cut(notice.empty()?modules_page?tr("Select only exact supported native code","Nur passenden nativen Code wählen"):tr("Selection is preparation; no Java execution","Auswahl ist Vorbereitung; kein Java"):notice,49),gold);
        if(target||modules_page)c.button(10,194,300,34,modules_page?tr("A Toggle selected","A Auswahl ändern"):tr("A Select target","A Ziel wählen"),false,total>0);
        else{c.button(10,194,api?146:300,34,tr("Y Refresh","Y Aktualisieren"));if(api)c.button(164,194,146,34,tr("SELECT Install","SELECT Installieren"),false,fabric_api_installable());}
        break;
    }
    case P::fabric_audit:{
        heading(tr("FABRIC DIAGNOSTICS","FABRIC-DIAGNOSE"));
        if(fabric_audit_busy){c.center(160,71,tr("Inspecting enabled archives...","Aktive Archive untersuchen..."),lime);c.box(10,85,300,10,ink);if(fabric_audit_total)c.box(10,85,int(300ull*std::min(fabric_audit_step,fabric_audit_total)/fabric_audit_total),10,green);c.button(10,194,300,34,tr("B Cancel","B Abbrechen"));break;}
        if(fabric_editor.changed())c.center(160,42,tr("Save the draft before audit.","Entwurf vor Prüfung speichern."),gold);
        else if(fabric_audit_ready){
            const auto& a=fabric_audit;
            c.text(12,40,cut(a.identity.game_version+" / Loader "+a.identity.fabric_loader,49),white);
            c.text(12,52,std::string(tr("API match: ","API passt: "))+(a.api_matches?tr("Yes","Ja"):tr("No","Nein")),a.api_matches?lime:gold);
            c.text(12,64,std::string(tr("Identity complete: ","Identität vollständig: "))+(a.identity_complete?tr("Yes","Ja"):tr("No","Nein")),a.identity_complete?lime:gold);
            c.text(12,76,std::to_string(a.unresolved)+tr(" unresolved / "," ungeklärt / ")+std::to_string(a.exact_conflicts)+tr(" conflicts"," Konflikte"),gold);
            c.text(12,88,std::to_string(a.disabled)+tr(" disabled / "," deaktiviert / ")+std::to_string(a.non_fabric)+tr(" not Fabric"," nicht Fabric"),muted);
            const size_t base=std::min(fabric_audit_offset,a.entries.size()>2?a.entries.size()-2:0);
            for(size_t i=base;i<std::min(a.entries.size(),base+2);++i){const auto& e=a.entries[i];const int y=100+22*int(i-base);c.box(10,y,300,21,tile);c.text(17,y+3,cut(e.artifact.mod_id.empty()?e.filename:e.artifact.mod_id+" "+e.artifact.version,45),white);c.text(17,y+13,!e.metadata_valid?tr("Metadata invalid","Metadaten ungültig"):!e.store_verified?tr("Local exact bytes; origin unverified","Lokale Bytes exakt; Herkunft ungeprüft"):!e.version_target_matches?tr("Target mismatch","Ziel stimmt nicht"):tr("Verified archive data only","Nur geprüfte Archivdaten"),e.metadata_valid&&e.version_target_matches&&e.store_verified?lime:gold);}
            c.button(10,166,146,23,tr("Earlier","Zurück"),false,base>0);c.button(164,166,146,23,tr("More","Weiter"),false,base+2<a.entries.size());
        }else c.center(160,83,tr("No audited profile yet","Noch kein geprüftes Profil"),muted);
        if(!fabric_audit_ready)c.center(160,122,tr("Requires exact saved game / Loader / API","Benötigt gespeichertes Spiel / Loader / API"),gold);
        c.center(160,155,cut(fabric_readiness.empty()?tr("Archive audit is not executable compatibility","Archivprüfung ist keine Laufzeitfreigabe"):fabric_readiness,49),gold);
        c.button(10,194,300,34,tr("A Audit enabled archives","A Aktive Archive prüfen"),false,controls.fabric.complete_selection()&&!fabric_editor.changed());break;
    }
    case P::mods:{
        heading(tr("NATIVE MODS","NATIVE MODS"));
        c.button(232,5,80,25,tr("Fabric","Fabric"));
        for(unsigned i=0;i<native_mod_count;++i){
            const int rh=140/int(native_mod_count);int y=36+rh*int(i);
            c.box(10,y,300,rh-1,focus==int(i)?0x304736:tile);
            if(focus==int(i))c.box(10,y,3,rh-1,lime);
            c.text(18,y+3,native_mod_name(i),white);
            c.text(18,y+13,cut(native_mod_desc(i),47),muted);
            c.text(278,y+3,mods.has(NativeMod(i))?"ON":"OFF",mods.has(NativeMod(i))?lime:muted);
        }
        c.center(160,180,notice.empty()?"Local client extensions / no Java JARs":cut(notice,49),gold);
        c.button(10,192,146,35,"Y Save",false,true);
        c.button(164,192,146,35,"X Packages");
        break;
    }
    case P::packages:{
        heading(tr("MOD LIBRARY","MOD BIBLIOTHEK"));
        c.button(232,5,80,25,tr("ZL Manage","ZL Verwalten"));
        const size_t base=package_selected/3*3;
        for(size_t i=base;i<std::min(packages.size(),base+3);++i){
            int y=36+31*int(i-base);const auto& p=packages[i];
            c.box(10,y,300,29,i==package_selected?0x304736:tile);
            c.text(18,y+4,cut(p.name,44),white);
            c.text(18,y+17,cut(std::string(package_kind_name(p.kind))+(p.enabled?tr(" / enabled"," / aktiv"):tr(" / disabled"," / inaktiv")),47),muted);
        }
        if(packages.empty()){
            c.center(160,67,"No packages found",white,2);
            c.center(160,92,"Copy JAR, MRPACK or ZIP to",muted);
            c.center(160,105,"/voxellink-mods-"+std::to_string(active_instance),lime);
        }else if(package_selected<packages.size()){
            const auto& p=packages[package_selected];
            c.text(12,134,"Game: "+cut(p.game.empty()?"Unknown":p.game,40),white);
            c.text(12,147,"Loader: "+cut(p.loader.empty()?"None/unknown":p.loader,38),muted);
            const bool java=p.kind==PackageKind::fabric||p.kind==PackageKind::quilt||p.kind==PackageKind::forge||p.kind==PackageKind::neoforge;
            c.text(12,160,p.kind==PackageKind::modrinth?"A Review required files":p.kind==PackageKind::resource?(p.filename==selected_texture?"A Review / rebuild selected pack":"A Review resource pack"):java&&p.valid&&p.enabled?tr("A Inspect data (not Java execution)","A Daten prüfen (kein Java)"):tr("Java runtime unsupported","Java-Laufzeit nicht unterstützt"),gold);
            c.text(12,173,tr("SELECT Resource stack: ","SELECT Ressourcenstapel: ")+std::to_string(pack_stack.size())+"/4",lime);
        }
        if(packages.empty())c.text(12,173,tr("SELECT Resource stack: ","SELECT Ressourcenstapel: ")+std::to_string(pack_stack.size())+"/4",lime);
        if(!notice.empty())c.center(160,185,cut(notice,49),gold);
        c.button(10,192,146,35,"X Rescan",false,true);
        c.button(164,192,146,35,"Y Modrinth");
        break;
    }
    case P::native_mod_inspection:{
        heading(tr("NATIVE DATA PREVIEW","NATIVE DATENVORSCHAU"));
        c.text(12,40,cut(native_mod_inspect_filename,49),white);
        if(native_mod_inspect_busy){
            c.center(160,66,tr("Inspecting selected archive...","Ausgewähltes Archiv wird geprüft..."),lime);
            c.box(10,82,300,10,ink);
            if(native_mod_inspect_total)c.box(10,82,int(300ull*std::min(native_mod_inspect_step,native_mod_inspect_total)/native_mod_inspect_total),10,green);
        }else if(native_mod_inspect_ready){
            const auto& r=native_mod_inspect_report;
            c.text(12,61,std::to_string(r.archive_entries)+tr(" archive entries / "," Archiveinträge / ")+std::to_string(r.ignored_entries)+tr(" ignored"," ignoriert"),muted);
            c.text(12,75,std::to_string(r.textures)+tr(" textures / "," Texturen / ")+std::to_string(r.unsupported_textures)+tr(" unsupported"," nicht unterstützt"),lime);
            c.text(12,89,std::to_string(r.models)+tr(" models / "," Modelle / ")+std::to_string(r.unsupported_models)+tr(" unsupported"," nicht unterstützt"),lime);
            c.text(12,103,std::to_string(r.variants)+tr(" variants / "," Varianten / ")+std::to_string(r.unsupported_variants)+tr(" unsupported"," nicht unterstützt"),muted);
            c.text(12,117,std::to_string(r.weighted_groups)+tr(" weighted / "," gewichtet / ")+std::to_string(r.multipart_blocks)+tr(" multipart structures"," mehrteilige Strukturen"),muted);
            c.text(12,131,std::to_string(r.advanced_unsupported)+tr(" advanced unsupported / "," komplexe nicht unterstützt / ")+std::to_string(r.decoded_bytes/1024)+" KiB",gold);
            c.text(12,145,std::to_string(r.bindable_variants)+tr(" static candidates; mapping needed"," statische Kandidaten; Zuordnung nötig"),gold);
        }else c.center(160,77,tr("No verified preview available","Keine geprüfte Vorschau"),gold);
        c.center(160,166,tr("Data preview only, no Java code executed.","Nur Datenvorschau, kein Java-Code ausgeführt."),gold);
        c.center(160,178,cut(notice,49),muted);
        c.button(10,192,300,35,native_mod_inspect_busy?tr("B Cancel","B Abbrechen"):tr("B Return","B Zurück"),false,true);break;
    }
    case P::package_actions:{
        heading(tr("PACKAGE","PAKET"));
        if(package_selected>=packages.size())break;
        const auto& package=packages[package_selected];
        c.text(12,40,cut(package.name,49),white,1);
        c.text(12,53,cut(package_kind_name(package.kind),49),muted);
        if(package.kind==PackageKind::resource)c.text(12,66,cut(format_description(package.resource_format,controls.input.layout),49),package.resource_format.status==ResourcePackFormatStatus::compatible?lime:gold);
        else c.text(12,66,cut("Game "+package.game+" / "+package.version,49),muted);
        if(!package.store_project.empty())c.text(12,78,package.store_receipt_present?tr("Receipt recorded; verified on update","Beleg gespeichert; Prüfung beim Update"):tr("Legacy name only; identity advisory","Dateiname allein; Identität ungeprüft"),gold);
        const bool content=package.kind==PackageKind::resource||package.kind==PackageKind::modrinth;
        const bool java=package.valid&&(package.kind==PackageKind::fabric||package.kind==PackageKind::quilt||package.kind==PackageKind::forge||package.kind==PackageKind::neoforge);
        c.button(10,86,300,28,content&&package.enabled?tr("A Review content","A Inhalt prüfen"):java&&package.enabled?tr("A Inspect native data","A Native Daten prüfen"):tr("No native execution","Keine native Ausführung"),false,(content||java)&&package.enabled);
        c.button(10,116,300,28,package.enabled?tr("Y Disable in library","Y Bibliothek deaktivieren"):tr("Y Enable in library","Y Bibliothek aktivieren"));
        c.button(10,146,300,28,tr("R Check update","R Update prüfen"),false,package.store_receipt_present&&!package.store_project.empty()&&!package.store_version.empty());
        c.button(10,176,300,28,tr("X Remove package","X Paket entfernen"));
        if(store_busy)c.button(10,208,300,30,tr("B Cancel","B Abbruch"));
        else if(package_recovery_available())c.button(10,208,300,30,tr("Recover removed archive","Entferntes Archiv wiederherstellen"));
        else c.center(160,220,cut(notice.empty()?"Java archives are not executable":notice,49),gold);
        break;
    }
    case P::package_remove_confirm:{
        heading(tr("REMOVE PACKAGE","PAKET ENTFERNEN"));
        c.center(160,65,tr("Remove this archive?","Archiv entfernen?"),white,2);
        if(package_selected<packages.size())c.center(160,97,cut(packages[package_selected].name,49),gold);
        c.center(160,119,tr("Archived for recovery; dependencies kept.","Wiederherstellbar; Abhängigkeiten bleiben."),muted);
        c.center(160,139,tr("Selected textures will be deactivated.","Gewählte Texturen werden deaktiviert."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Entfernen"),false,true);break;
    }
    case P::package_recovery:{
        heading(tr("RECOVER PACKAGE","PAKET WIEDERHERSTELLEN"));
        const size_t base=retired_package_selected/5*5;
        for(size_t i=base;i<std::min(retired_packages.size(),base+5);++i){
            const auto& row=retired_packages[i];const int y=36+28*int(i-base);
            c.box(10,y,300,27,i==retired_package_selected?0x304736:tile);
            c.text(17,y+5,cut(row.original_name,44),white);
            c.text(17,y+17,std::to_string(row.bytes/1024)+" KiB / "+(row.original_known?tr("Original name","Originalname"):tr("Stored name","Gespeicherter Name")),muted);
        }
        c.button(10,185,146,40,tr("A Restore","A Wiederherstellen"),false,true);
        c.button(164,185,146,40,tr("X Delete","X Löschen"));break;
    }
    case P::package_purge_confirm:{
        heading(tr("DELETE ARCHIVE","ARCHIV LÖSCHEN"));
        c.center(160,67,tr("Permanently delete archive?","Archiv dauerhaft löschen?"),white,2);
        if(auto* row=retired_package())c.center(160,101,cut(row->original_name,49),gold);
        c.center(160,139,tr("Other files and profiles remain untouched.","Andere Dateien und Profile bleiben."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Delete","A Löschen"),false,true);break;
    }
    case P::store_filters:{
        heading(tr("PROJECT FILTERS","PROJEKTFILTER"));
        const bool fabric_locked=controls.fabric.enabled&&store_kind!=StoreKind::resourcepack;
        c.text(12,36,tr("Pack preference: ","Paket-Präferenz: ")+(fabric_locked?controls.fabric.target_game:version_name),lime);
        const char* options[]={tr("Any loader","Alle Loader"),"Fabric","Forge","NeoForge","Quilt"};
        for(unsigned i=0;i<5;++i){
            c.box(10,48+24*int(i),300,22,(fabric_locked?i==1:i==store_loader_index)?green:tile);
            c.text(18,55+24*int(i),options[i],fabric_locked&&i!=1?muted:white);
        }
        c.center(160,178,fabric_locked?tr("Saved Fabric profile requires Fabric archives.","Fabric-Profil benötigt Fabric-Archive."):tr("Loader filter does not enable Java mods.","Loaderfilter aktiviert keine Java-Mods."),muted);
        c.button(10,192,300,35,tr("A Apply filter","A Filter anwenden"),false,true);break;
    }
    case P::local_pack_stack:{
        heading(tr("PACK STACK","PAKET STAPEL"));
        c.button(232,5,80,25,tr("Clear","Leeren"));
        for(size_t i=0;i<resource_pack_stack_cap;++i){
            const int y=36+23*int(i);const bool present=i<pack_stack_candidate.size();
            c.box(10,y,300,22,present&&i==pack_stack_selected?0x304736:tile);
            c.text(16,y+5,std::to_string(i+1)+(present?": "+cut(pack_stack_candidate[i],27):tr(": Empty",": Leer")),present?white:muted);
            if(present){
                const auto row=std::find_if(packages.begin(),packages.end(),[&](const auto& pack){return pack.filename==pack_stack_candidate[i];});
                const auto format=row==packages.end()?ResourcePackFormatStatus::unknown:row->resource_format.status;
                c.text(208,y+5,format_badge(format),format==ResourcePackFormatStatus::compatible?lime:gold);
                c.text(240,y+5,"<",lime);c.text(281,y+5,">",lime);
            }
        }
        auto sources=pack_stack_sources();
        c.button(10,132,46,26,"<",false,!sources.empty()&&pack_stack_source>0);
        c.button(264,132,46,26,">",false,pack_stack_source+1<sources.size());
        c.center(160,139,sources.empty()?tr("No additional enabled packs","Keine weiteren aktiven Pakete"):cut(packages[sources[std::min(pack_stack_source,sources.size()-1)]].filename,32),muted);
        c.button(10,161,146,22,tr("Y Add","Y Hinzufügen"),false,!sources.empty()&&pack_stack_candidate.size()<resource_pack_stack_cap);
        c.button(164,161,146,22,tr("X Remove","X Entfernen"),false,!pack_stack_candidate.empty());
        c.button(10,192,300,35,pack_stack_candidate.empty()?tr("A Review original graphics","A Originalgrafik prüfen"):tr("A Review ordered stack (max 32 MiB)","A Stapel prüfen (max 32 MiB)"),false,pack_stack_candidate_valid());
        c.center(160,232,cut(notice.empty()?tr("Higher row number wins / left-right reorder","Höhere Nummer gewinnt / links-rechts ordnen"):notice,49),notice.empty()?muted:gold);break;
    }
    case P::texture_confirm:{
        heading(pack_stack_review?tr("REVIEW PACK STACK","PAKETSTAPEL PRÜFEN"):tr("RESOURCE PACK","RESSOURCENPAKET"));
        c.text(12,47,pack_stack_review?std::to_string(pack_stack_candidate.size())+tr(" ordered local packs"," sortierte lokale Pakete"):cut(texture_candidate.empty()?selected_texture:texture_candidate,48),white);
        unsigned format_warnings=0;
        const auto format_of=[&](const std::string& name){
            const auto row=std::find_if(packages.begin(),packages.end(),[&](const auto& pack){return pack.filename==name;});
            return row!=packages.end()&&row->resource_format.status==ResourcePackFormatStatus::compatible;
        };
        if(pack_stack_review){for(const auto& name:pack_stack_candidate)if(!format_of(name))++format_warnings;}
        else if(!texture_candidate.empty()&&!format_of(texture_candidate))++format_warnings;
        if(format_warnings)c.text(12,61,std::to_string(format_warnings)+tr(" format warnings; projection is separate"," Formatwarnungen; Projektion separat"),gold);
        if(texture_projection_busy)c.text(12,76,"Preparing verified native graphics...",lime);
        else if((pack_stack_review&&pack_stack_candidate.empty())||(!pack_stack_review&&texture_candidate.empty()))c.text(12,76,"Restore original textures at next join.",lime);
        else if(texture_full_model){
            c.text(12,76,std::to_string(texture_models)+" model / item definitions",lime);
            c.text(12,92,std::to_string(texture_changed)+" candidate textures",lime);
            c.text(12,110,std::to_string(texture_skipped)+" unknown or nonvisual entries",gold);
            c.text(12,125,"Native projection; no Java code or shaders.",muted);
            c.text(12,140,"Server remains authority for gameplay.",muted);
            if(!texture_audio_status.empty())c.text(12,155,cut(texture_audio_status,47),gold);
        }else{
            c.text(12,76,std::to_string(texture_changed)+" compatible replacement tiles",lime);
            c.text(12,92,std::to_string(texture_skipped)+" unsupported or other entries",gold);
            c.text(12,110,"Static 16x16 textures; same alpha type.",muted);
            c.text(12,125,"Models, shaders and animations unchanged.",muted);
            c.text(12,140,"Applies on verified vanilla 779 servers.",muted);
        }
        if(!pack_stack_review&&!texture_candidate.empty()&&!pack_stack.empty())c.center(160,161,tr("Replaces current local pack stack.","Ersetzt aktuellen lokalen Paketstapel."),muted);
        c.center(160,177,cut(notice,49),gold);
        c.button(10,192,300,35,texture_projection_busy?"B Cancel preparation":"A Save selection",false,texture_projection_busy||!pack_stack_review||pack_stack_review_ready);
        break;
    }
    case P::pack_confirm:{
        heading(tr("MODPACK FILES","MODPACK DATEIEN"));
        c.text(12,46,cut(pack_filename,48),white);
        c.text(12,64,std::to_string(pack_plan.files.size())+" required files / "+std::to_string(pack_plan.bytes/1024)+" KiB",lime);
        c.text(12,80,std::to_string(pack_plan.optional)+" optional / "+std::to_string(pack_plan.server_only)+" server-only skipped",muted);
        c.text(12,96,cut(std::to_string(pack_plan.unsupported)+" skipped / "+std::to_string(pack_plan.overrides.size())+" config files",49),gold);
        c.button(10,110,300,28,pack_include_optional?tr("Y Optional files included","Y Optionale Dateien"):tr("Y Required files only","Y Nur Pflichtdateien"));
        c.box(10,139,300,10,ink);
        if(pack_plan.bytes)c.box(10,139,int(300ull*std::min(store_bytes,pack_plan.bytes)/pack_plan.bytes),10,green);
        c.center(160,156,std::to_string(store_bytes/1024)+" KiB",white);
        c.center(160,180,cut(notice,49),gold);
        c.button(10,192,300,35,store_busy?"B Cancel":"A Acquire listed files",false,!pack_plan.files.empty());
        break;
    }
    case P::store:{
        heading("MODRINTH");
        c.button(232,5,80,25,"Filter");
        c.text(12,37,cut(std::string(store_kind_name(store_kind))+" / "+version_name,32),lime);
        c.button(212,34,98,25,"R Search");
        c.text(12,49,cut(store_query.empty()?"Popular projects":store_query,31),muted);
        const size_t base=store_selected/3*3;
        for(size_t i=base;i<std::min(store_projects.size(),base+3);++i){
            int y=63+31*int(i-base);
            c.box(10,y,300,29,i==store_selected?0x304736:tile);
            c.text(18,y+5,cut(store_projects[i].title,44),white);
            c.text(18,y+18,cut(store_projects[i].author.empty()?store_projects[i].description:"By "+store_projects[i].author+" / "+store_projects[i].description,47),muted);
        }
        if(store_projects.empty())c.center(160,94,store_busy?"Loading projects...":"No projects loaded",white);
        c.button(10,158,62,22,"< Prev",false,store_offset>0);
        c.button(75,158,170,22,"Y Popular / page "+std::to_string(store_offset/12+1));
        c.button(248,158,62,22,"Next >",false,store_projects.size()==12&&store_offset<1200);
        c.center(160,183,cut(notice,49),gold);
        if(store_busy)c.button(10,192,300,35,"B Cancel");
        else{c.button(10,192,146,35,"X Category");c.button(164,192,146,35,"A Details",false,!store_projects.empty());}
        break;
    }
    case P::store_confirm:{
        heading(store_update_mode?tr("UPDATE PACKAGE","PAKET UPDATE"):tr("DOWNLOAD FILE","DOWNLOAD"));
        c.text(12,42,cut(store_file.filename,48),white);
        c.text(12,55,"Version: "+cut(store_file.title,36),muted);
        const bool java=store_kind==StoreKind::mod;
        std::string coherent_loader=store_file.loader;
        if(java&&store_dependency_checked){
            auto chosen=std::find_if(store_install_plan.required.begin(),store_install_plan.required.end(),[&](const auto& f){return f.project==store_file.project&&f.version==store_file.version;});
            if(chosen!=store_install_plan.required.end())coherent_loader=chosen->loader;
        }
        c.text(12,68,cut("Game "+store_file.game+" / "+coherent_loader+(java&&store_dependency_checked?tr(" (resolved)"," (passend)"):""),49),muted);
        const uint64_t bytes=java&&store_dependency_checked?store_install_plan.bytes:store_file.size;
        c.text(12,82,std::to_string(bytes/1024)+" KiB / verified digests",lime);
        if(java){
            c.text(12,96,store_dependency_checked?std::to_string(store_install_plan.required.size())+tr(" required archives"," Pflichtarchive"):tr("Dependency closure unresolved","Abhängigkeiten ungeklärt"),store_dependency_checked?lime:gold);
            c.text(12,109,store_dependency_checked?std::to_string(store_install_plan.optional.size())+tr(" optional, not fetched"," optional, nicht geladen"):cut(store_dependency_note,49),muted);
        }
        c.text(12,124,tr("Archives only; no Java execution.","Nur Archive; keine Java-Ausführung."),gold);
        c.box(10,139,300,10,ink);
        if(bytes)c.box(10,139,int(300ull*std::min<uint64_t>(store_bytes,bytes)/bytes),10,green);
        c.center(160,156,std::to_string(store_bytes/1024)+" KiB",white);
        c.center(160,180,cut(notice,49),gold);
        c.button(10,192,300,35,store_busy?tr("B Cancel","B Abbruch"):java&&!store_dependency_checked?tr("Dependencies unresolved","Abhängigkeiten ungeklärt"):tr("A Download / verify","A Laden und prüfen"),false,!java||store_dependency_checked);
        break;
    }
    case P::resources:{
        heading(tr("RESOURCES","RESSOURCEN"));
        c.text(15,43,"Assets "+version_name,white,2);
        c.text(15,66,resource_generating?tr("Preparing native resources","Native Ressourcen vorbereiten"):tr("Verified official metadata and assets","Geprüfte offizielle Ressourcen"),muted);
        c.text(15,80,catalog_checking?tr("Checking installed game data","Spieldaten werden geprüft"):catalog_present?tr("Native resource catalog ready","Nativer Katalog bereit"):tr("Native catalog required","Nativer Katalog benötigt"),catalog_present?lime:gold);
        if(resource_bound||resource_unknown||resource_icons){
            c.text(15,96,std::to_string(resource_bound)+" "+tr("mapped states","Blockzustaende")+" / "+std::to_string(resource_unknown)+" "+tr("unknown","unbekannt"),lime);
            c.text(15,106,std::to_string(resource_icons)+" "+tr("item icons","Item-Symbole"),muted);
        }else c.text(15,96,tr("Native graphics and gameplay data","Native Grafik und Spieldaten"),muted);
        if(resource_state!=ResourceState::working){
            c.button(10,115,server_model_review_available?146:300,20,server_model_review_available?tr("Y Storage","Y Speicher"):tr("Y Storage & cleanup","Y Speicher und Wartung"));
            if(server_model_review_available)c.button(164,115,146,20,tr("Model cache","Modellcache"));
        }
        else c.text(15,126,tr("Private download; no Java runtime.","Privater Download; keine Java-Laufzeit."),muted);
        c.box(10,139,300,10,ink);
        if(resource_total)c.box(10,139,int(300ull*std::min(resource_bytes,resource_total)/resource_total),10,green);
        c.center(160,153,resource_generating?std::to_string(resource_bytes)+" / "+std::to_string(resource_total)+" steps":std::to_string(resource_bytes/1024)+" / "+std::to_string(resource_total/1024)+" KiB",white);
        c.center(160,170,cut(notice,49),gold);
        c.button(232,5,80,25,tr("R Tasks","R Aufgaben"));
        if(resource_state==ResourceState::working)c.button(10,185,300,42,tr("B Cancel","B Abbrechen"),false,true);
        else{c.button(10,185,202,42,catalog_checking?tr("Checking game data","Spieldaten prüfen"):tr("A Install / repair","A Installieren / reparieren"),false,!catalog_checking);
             c.button(220,185,90,42,tr("Sounds","Sounds"),false,!catalog_checking);}

        break;
    }
    case P::server_model_prepare:{
        heading(tr("SERVER MODEL CACHE","SERVER-MODELLCACHE"));
        c.text(12,40,cut(server_model_review_endpoint,48),white);
        c.text(12,57,std::to_string(server_model_review_layers)+tr(" reviewed server layers"," geprüfte Serverebenen"),lime);
        c.text(12,73,tr("Exact already downloaded archives only.","Nur exakt geladene Archive."),muted);
        c.text(12,87,tr("Prepare while disconnected. May take minutes.","Offline vorbereiten. Kann Minuten dauern."),muted);
        c.text(12,101,tr("Next join independently checks the same stack.","Nächster Beitritt prüft den Stapel erneut."),muted);
        c.text(12,115,tr("No automatic reconnect or activation.","Kein automatischer Beitritt oder Aktivierung."),muted);
        c.box(10,139,300,10,ink);
        if(server_model_review_total)c.box(10,139,int(300ull*std::min(server_model_review_step,server_model_review_total)/server_model_review_total),10,green);
        c.center(160,170,cut(notice,49),gold);
        c.button(10,185,300,42,server_model_review_busy?tr("B Cancel","B Abbrechen"):tr("A Prepare offline","A Offline vorbereiten"),false,server_model_review_busy||server_model_review_available);break;
    }
    case P::sound_library:{
        heading(tr("SOUND EFFECTS","SOUNDEFFEKTE"));
        c.text(14,44,tr("Optional verified nonmusical effects","Optionale geprüfte nichtmusikalische Effekte"),white);
        c.text(14,61,tr("No music or records are downloaded.","Keine Musik oder Schallplatten."),muted);
        c.text(14,81,std::to_string(sound_library_available)+" "+tr("verified objects (last install)","geprüfte Objekte (letzter Download)"),lime);
        c.text(14,96,std::to_string(sound_library_cached)+" "+tr("decoded this session","in dieser Sitzung dekodiert"),muted);
        c.text(14,110,std::to_string(official_audio_count)+" "+tr("short built-in effect samples","kurze vorhandene Effekte"),muted);
        c.box(10,129,300,10,ink);
        if(sound_library_total)c.box(10,129,int(300ull*std::min(sound_library_bytes,sound_library_total)/sound_library_total),10,green);
        c.center(160,146,sound_library_total?std::to_string(sound_library_bytes/1024)+"/"+std::to_string(sound_library_total/1024)+" KiB":tr("Starter up to 8 / Full up to 96 MiB","Starter bis 8 / Voll bis 96 MiB"),white);
        c.center(160,161,tr("Long or unsupported samples may not play.","Lange oder inkompatible Effekte evtl. stumm."),muted);
        c.center(160,173,cut(notice,49),gold);
        if(sound_library_busy)c.button(10,185,300,42,tr("B Cancel","B Abbrechen"),false,true);
        else{c.button(10,185,146,42,tr("X Starter","X Starter"));c.button(164,185,146,42,tr("A Full library","A Vollständig"),false,true);}
        break;
    }
    case P::sound_full_confirm:{
        heading(tr("FULL EFFECTS","VOLLE EFFEKTE"));
        c.center(160,56,tr("Download full sound effect library?","Volle Effektbibliothek herunterladen?"),white);
        c.center(160,85,tr("Up to 96 MiB of local storage","Bis zu 96 MiB lokaler Speicher"),gold);
        c.center(160,110,tr("Nonmusical effects only; no music.","Nur nichtmusikalische Effekte."),muted);
        c.center(160,133,tr("Some formats and long sounds unsupported.","Einige Formate und lange Effekte fehlen."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Download","A Download"),false,true);break;
    }
    case P::resource_storage:{
        heading(tr("GAME STORAGE","SPIELSPEICHER"));
        c.text(14,39,storage_available_known?tr("SD free: ","SD frei: ")+std::to_string(storage_available_bytes/(1024ull*1024))+" MiB":tr("SD free: unavailable","SD frei: unbekannt"),storage_available_known?lime:gold);
        c.text(14,55,tr("Cached source archives","Zwischengespeicherte Quellen"),white);
        c.text(14,69,std::to_string(source_cache_bytes/1024)+" KiB",lime);
        c.text(14,83,tr("Installed game resources remain available.","Installierte Spielressourcen bleiben erhalten."),muted);
        c.text(14,104,tr("Older generated catalogs","Ältere generierte Kataloge"),white);
        c.text(14,121,std::to_string(obsolete_catalogs.count)+" / "+std::to_string(obsolete_catalogs.bytes/1024)+" KiB",lime);
        c.text(14,138,tr("Verified files only; active catalog retained.","Nur geprüfte Dateien; aktiver Katalog bleibt."),muted);
        if(obsolete_catalogs.protected_count)c.text(14,151,std::to_string(obsolete_catalogs.protected_count)+tr(" retained for packs / "," für Pakete behalten / ")+std::to_string(obsolete_catalogs.protected_bytes/1024)+" KiB",gold);
        c.center(160,166,cut(notice,49),gold);
        c.button(10,185,146,40,tr("X Clear cache","X Cache leeren"),false,source_cache_bytes!=0);
        c.button(164,185,146,40,tr("Y Old catalogs","Y Alte Kataloge"),false,obsolete_catalogs.count!=0);break;
    }
    case P::obsolete_catalog_confirm:{
        heading(tr("REMOVE OLD DATA","ALTE DATEN LÖSCHEN"));
        c.center(160,57,tr("Remove older generated catalogs?","Alte generierte Kataloge löschen?"),white);
        c.center(160,84,std::to_string(obsolete_catalogs.count)+" / "+std::to_string(obsolete_catalogs.bytes/1024)+" KiB",gold);
        c.center(160,112,tr("Files must pass exact integrity checks.","Dateien müssen exakt geprüft werden."),muted);
        c.center(160,132,tr("Active catalog and sources are retained.","Aktiver Katalog und Quellen bleiben erhalten."),muted);
        if(obsolete_catalogs.protected_count)c.center(160,147,std::to_string(obsolete_catalogs.protected_count)+tr(" retained for resource packs"," für Ressourcenpakete behalten"),gold);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Löschen"),false,true);break;
    }
    case P::clear_source_confirm:case P::repair_certificates_confirm:{
        const bool cache=page==P::clear_source_confirm;
        heading(cache?tr("SOURCE CACHE","QUELLCACHE"):tr("SECURE CONNECTION","SICHERE VERBINDUNG"));
        c.center(160,59,cache?tr("Remove cached source archives?","Quellarchive entfernen?"):tr("Repair secure connection?","Sichere Verbindung reparieren?"),white);
        if(cache){
            c.center(160,84,std::to_string(source_cache_bytes/1024)+" KiB",gold);
            c.center(160,107,tr("Game data and sounds are retained.","Spieldaten und Töne bleiben erhalten."),muted);
            c.center(160,130,tr("Source downloads may be needed later.","Quellen ggf. erneut herunterladen."),muted);
        }else{
            c.center(160,84,tr("Restore reviewed built-in certificates.","Geprüfte Zertifikate wiederherstellen."),gold);
            c.center(160,107,tr("Prior files are kept for recovery.","Alte Dateien bleiben zur Wiederherstellung."),muted);
            c.center(160,130,tr("Certificate checks remain enabled.","Zertifikatprüfung bleibt aktiv."),muted);
        }
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,cache?tr("A Remove","A Löschen"):tr("A Repair","A Reparieren"),false,true);break;
    }
    case P::maintenance_log:{
        heading(tr("APP LOG","APP PROTOKOLL"));
        c.button(232,5,80,25,tr("X Refresh","X Neu laden"));
        c.text(10,36,interrupted_previous_session?tr("Previous session interrupted","Letzte Sitzung unterbrochen"):tr("Local maintenance events","Lokale Wartungsereignisse"),interrupted_previous_session?gold:muted);
        for(size_t i=maintenance_offset;i<std::min(maintenance_lines.size(),maintenance_offset+8);++i){
            const int y=54+16*int(i-maintenance_offset);
            c.box(10,y,300,15,tile);c.text(14,y+4,cut(maintenance_lines[i],47),white);
        }
        if(maintenance_lines.empty())c.center(160,104,tr("No maintenance events","Keine Wartungsereignisse"),muted);
        c.button(10,190,146,35,tr("< Earlier","< Früher"));c.button(164,190,146,35,tr("Later >","Später >"));break;
    }
    case P::update_history:{
        heading(tr("UPDATE FILES","UPDATE DATEIEN"));
        c.button(232,5,80,25,tr("X Refresh","X Neu laden"));
        const size_t base=update_history_selected/5*5;
        for(size_t i=base;i<std::min(update_history.size(),base+5);++i){
            const auto& file=update_history[i];const int y=36+25*int(i-base);
            c.box(10,y,300,24,i==update_history_selected?0x304736:tile);
            c.text(18,y+4,cut(file.release.tag+" / r"+std::to_string(file.release.revision),45));
            c.text(18,y+14,std::to_string(file.release.size/1024)+" KiB",lime);
        }
        if(update_history.empty())c.center(160,89,tr("No verified staged update files","Keine geprüften Update-Dateien"),muted);
        else if(update_history_selected<update_history.size()){
            const auto& file=update_history[update_history_selected];
            c.center(160,169,cut(file.release.filename,49),white);
        }
        c.center(160,185,tr("Stored checksum verified locally, not signature.","Lokale Prüfsumme geprüft, keine Signatur."),muted);
        c.center(160,202,tr("Install manually through your CIA manager.","Manuell im CIA-Manager installieren."),lime);
        c.center(160,219,tr("B Return / X Refresh","B Zurück / X Neu laden"),muted);break;
    }
    case P::updates:{
        heading(tr("APP UPDATES","APP UPDATES"));
        if(!update_busy)c.button(232,5,80,25,tr("Y History","Y Verlauf"));
        c.center(160,47,tr("VoxelLink3DS maintenance","VoxelLink3DS Wartung"),white,2);
        c.center(160,81,update_available?tr("Verified release available","Geprüftes Update verfügbar"):tr("Check official releases","Offizielle Releases prüfen"),update_available?lime:muted);
        if(!update_tag.empty())c.center(160,100,cut(update_tag,49),white);
        if(update_staged)c.center(160,117,tr("Package ready for CIA manager","Paket bereit für CIA Manager"),lime);
        else c.center(160,117,tr("No automatic installation","Keine automatische Installation"),muted);
        c.box(10,139,300,10,ink);
        if(update_total)c.box(10,139,int(300ull*std::min(update_bytes,update_total)/update_total),10,green);
        c.center(160,153,update_total?std::to_string(update_bytes/1024)+"/"+std::to_string(update_total/1024)+" KiB":"",muted);
        c.center(160,170,cut(notice,49),gold);
        if(update_busy)c.button(10,185,300,42,tr("B Cancel","B Abbruch"));
        else{
            c.button(10,185,146,42,tr("X Check","X Prüfen"),false,true);
            c.button(164,185,146,42,update_staged?tr("Staged","Bereit"):tr("A Download","A Download"),false,update_available&&!update_staged);
        }
        break;
    }
    case P::downloads:{
        heading(tr("DOWNLOAD TASKS","DOWNLOADS"));
        auto row=[&](int y,const char* label,bool working,uint64_t done,uint64_t total,bool steps){
            c.box(10,y,300,46,tile);c.text(16,y+5,label,lime);
            std::string progress=working?std::to_string(steps?done:done/1024)+(total?"/"+std::to_string(steps?total:total/1024):"")+(steps?" steps":" KiB"):tr("Idle","Inaktiv");
            c.text(16,y+17,progress,muted);
            c.box(16,y+31,196,7,ink);
            if(total)c.box(16,y+31,int(196ull*std::min(done,total)/total),7,green);
            if(working)c.button(220,y,90,42,tr("Cancel","Abbruch"));
        };
        row(36,tr("Game installation","Spielinstallation"),resource_state==ResourceState::working,resource_bytes,resource_total,resource_generating);
        row(88,tr("Version catalog","Versionsliste"),version_busy,version_bytes,0,false);
        row(140,tr("Package / modpack","Paket / Modpack"),store_busy,store_bytes,store_file.size?store_file.size:pack_plan.bytes,false);
        c.box(10,192,300,34,tile);
        c.text(16,197,tr("Sound effects","Soundeffekte"),lime);
        c.text(16,209,sound_library_busy?std::to_string(sound_library_bytes/1024)+"/"+std::to_string(sound_library_total/1024)+" KiB":tr("Idle","Inaktiv"),muted);
        if(sound_library_busy)c.button(220,192,90,32,tr("Cancel","Abbruch"));
        c.center(160,230,cut(notice,49),gold);break;
    }
    case P::cleanup_retired_confirm:{
        heading(tr("FREE STORAGE","SPEICHER FREIGEBEN"));
        c.center(160,67,tr("Remove retired profiles?","Alte Profile löschen?"),white,2);
        c.center(160,96,std::to_string(retired_count)+tr(" retired generations"," alte Generationen"),gold);
        c.center(160,113,std::to_string(retired_bytes/1024)+tr(" KiB local files"," KiB lokale Dateien"),gold);
        c.center(160,141,tr("This permanently removes retired files.","Alte Dateien werden dauerhaft gelöscht."),muted);
        c.center(160,156,tr("Active profiles are not affected.","Aktive Profile bleiben erhalten."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Löschen"),false,true);break;
    }
    case P::accounts:{
        heading(tr("ACCOUNTS","KONTEN"));
        c.button(232,5,80,25,tr("Y Repair","Y Reparatur"));
        for(unsigned i=0;i<3;i++){
            int y=38+40*int(i);
            c.box(10,y,300,38,i==account_selected?0x304736:tile);
            c.text(18,y+6,account_present[i]&&!account_labels[i].empty()?cut(account_labels[i],34):tr("Account ","Konto ")+std::to_string(i+1),white);
            c.text(18,y+21,account_present[i]?tr("Protected saved account","Geschütztes Konto"):tr("Sign in to add an account","Anmelden und Konto hinzufügen"),muted);
            if(i==active_account)c.text(254,y+6,tr("Active","Aktiv"),lime);
        }
        c.center(160,166,cut(notice.empty()?tr("Account data stays on this device","Kontodaten bleiben auf diesem Gerät"):notice,49),gold);
        c.button(10,185,146,40,account_selected==active_account?tr("A Manage","A Verwalten"):account_present[account_selected]?tr("A Switch","A Wechseln"):tr("A Sign in","A Anmelden"),false,true);
        c.button(164,185,146,40,tr("X Remove","X Entfernen"));
        break;
    }
    case P::remove_account_confirm:{
        heading(tr("REMOVE ACCOUNT","KONTO ENTFERNEN"));
        c.center(160,65,tr("Remove saved account?","Konto entfernen?"),white,2);
        c.center(160,99,tr("Account ","Konto ")+std::to_string(account_selected+1),gold);
        c.center(160,120,tr("Only protected local sign-in is removed.","Nur die lokale Anmeldung wird entfernt."),muted);
        c.center(160,141,tr("Your Microsoft account remains active.","Microsoft-Konto bleibt bestehen."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Entfernen"),false,true);
        break;
    }
    case P::version_remove_confirm:{
        heading(tr("REMOVE VERSION","VERSION ENTFERNEN"));
        c.center(160,60,tr("Remove unused version metadata?","Ungenutzte Version entfernen?"),white);
        c.center(160,89,cut(version_remove_id,48),gold);
        c.center(160,117,tr("Shared native resources remain installed.","Gemeinsame native Ressourcen bleiben."),muted);
        c.center(160,137,tr("Only verified metadata files are removed.","Nur geprüfte Metadaten werden entfernt."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Entfernen"),false,true);break;
    }
    case P::versions:{
        heading(tr("VERSIONS","VERSIONEN"));
        c.button(232,5,80,25,tr("R Search","R Suche"));
        const auto list=visible_versions();
        const auto found=std::find(list.begin(),list.end(),version_selected);
        const size_t selected_row=found==list.end()?0:size_t(found-list.begin());
        const size_t base=selected_row/5*5;
        for(size_t row=base;row<std::min(list.size(),base+5);++row){
            const auto idx=list[row];const auto& entry=versions[idx];const int y=36+25*int(row-base);
            c.box(10,y,300,24,row==selected_row?0x304736:tile);
            c.text(18,y+4,cut(entry.id,29),white);
            const bool installed=entry.playable()&&installed_versions.count(entry.id)!=0;
            const bool legacy_assets=entry.playable()&&!installed&&entry.id==version_name&&catalog_present;
            c.text(18,y+14,installed?tr("Installed resources","Installiert"):legacy_assets?tr("Legacy resources","Alte Ressourcen"):
                entry.kind==VersionKind::release?tr("Release","Version"):entry.kind==VersionKind::snapshot?"Snapshot":"Legacy",installed?lime:muted);
            c.text(202,y+9,entry.playable()?(version_capability(entry.protocol).native_live_qualified?tr("Playable","Spielbar"):tr("Test pending","Test offen")):tr("Browse only","Nur ansehen"),entry.playable()?lime:muted);
        }
        if(list.empty()){
            c.center(160,70,versions.empty()?tr("Version catalog not loaded","Versionsliste nicht geladen"):tr("No matching versions","Keine passenden Versionen"),muted);
            c.center(160,92,tr("Current: ","Aktuell: ")+version_name,lime);
        }
        c.button(10,164,92,24,tr("X Refresh","X Neu laden"));
        c.button(106,164,104,24,playable_only?tr("Y Playable","Y Spielbar"):releases_only?tr("Y Releases","Y Versionen"):tr("Y All","Y Alle"));
        c.text(218,172,std::to_string(list.size())+" "+tr("versions","Versionen"),muted);
        if(!version_query.empty())c.text(68,28,cut(version_query,27),lime);
        else c.center(160,28,tr("Resource preference; server version auto-detected","Ressourcenwahl; Serverversion automatisch"),muted);
        if(!version_busy&&!list.empty()&&removable_version(versions[list[selected_row]].id))c.text(10,232,tr("SELECT Remove unused metadata","SELECT Ungenutzte Metadaten entfernen"),muted);
        if(version_busy)c.button(10,192,300,35,"B Cancel "+std::to_string(version_bytes/1024)+" KiB");
        else c.button(10,192,300,35,!notice.empty()?cut(notice,45):!list.empty()&&versions[list[selected_row]].playable()?tr("A Select resources","A Ressourcen wählen"):tr("Unsupported version","Nicht unterstützt"),false,!list.empty()&&versions[list[selected_row]].playable());
        break;
    }
    case P::instance_tools:{
        heading(tr("PROFILE TOOLS","PROFIL WERKZEUGE"));
        const bool present=focus>=0&&focus<int(instance_count)&&instance_present[unsigned(focus)];
        c.text(12,37,present?tr("Export: ","Export: ")+instance_names[unsigned(focus)]:tr("Import to empty slot","In freien Platz importieren"),lime);
        c.text(12,52,tr("Local bundles, no account data","Lokale Pakete, keine Kontodaten"),muted);
        const size_t base=export_selected/4*4;
        for(size_t i=base;i<std::min(instance_exports.size(),base+4);++i){
            const int y=65+28*int(i-base);const auto& item=instance_exports[i];
            c.box(10,y,300,27,i==export_selected?0x304736:tile);
            c.text(17,y+5,cut(item.name,33),white);
            c.text(17,y+17,cut(item.version+" / "+std::to_string(item.bytes/1024)+" KiB / "+(item.digest_manifest?tr("SHA256","SHA256"):tr("Legacy","Altformat")),46),item.digest_manifest?muted:gold);
        }
        if(instance_exports.empty())c.center(160,102,tr("No exported profiles","Keine exportierten Profile"),muted);
        c.button(10,181,146,20,tr("X Refresh","X Neu laden"));
        c.button(164,181,146,20,tr("Trash: ","Papierkorb: ")+std::to_string(retired_count),false,retired_count!=0);
        c.button(10,204,300,30,present?tr("A Export selected profile","A Profil exportieren"):tr("A Import selected bundle","A Paket importieren"),false,present||!instance_exports.empty());break;
    }
    case P::export_confirm:case P::import_confirm:{
        const bool exporting=page==P::export_confirm;
        heading(exporting?tr("EXPORT PROFILE","PROFIL EXPORTIEREN"):tr("IMPORT PROFILE","PROFIL IMPORTIEREN"));
        c.center(160,60,exporting?tr("Create local profile bundle?","Lokales Profilpaket erstellen?"):tr("Import local profile bundle?","Lokales Profilpaket importieren?"),white);
        if(exporting&&focus>=0&&focus<int(instance_count))c.center(160,84,cut(instance_names[unsigned(focus)],46),gold);
        else if(export_selected<instance_exports.size()){
            const auto& bundle=instance_exports[export_selected];c.center(160,84,cut(bundle.name,46),gold);
            c.center(160,98,bundle.digest_manifest?tr("SHA256 checked on import","SHA256 beim Import geprüft"):tr("Legacy bundle: no checksum","Altformat ohne Prüfsumme"),bundle.digest_manifest?muted:gold);
        }
        c.center(160,113,tr("Settings, worlds and allowed packages.","Einstellungen, Welten und erlaubte Pakete."),muted);
        c.center(160,136,tr("No accounts or proprietary base data.","Keine Konten oder proprietären Basisdaten."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,exporting?tr("A Export","A Exportieren"):tr("A Import","A Importieren"),false,true);break;
    }
    case P::instances:{
        heading(tr("INSTANCES","PROFILE"));
        c.button(232,5,80,25,tr("Y Tools","Y Werkzeug"));
        for(unsigned i=0;i<instance_count;++i){
            int y=36+34*int(i);
            c.box(10,y,300,32,focus==int(i)?0x304736:tile);
            if(focus==int(i))c.box(10,y,3,32,lime);
            c.text(18,y+6,instance_present[i]?instance_names[i]:tr("Empty profile slot","Freier Profilplatz"));
            c.text(18,y+19,instance_present[i]?"Assets "+instance_versions[i]+" / "+std::to_string(instance_bytes[i]/1024)+" KiB":tr("Create or duplicate","Erstellen oder kopieren"),muted);
            if(active_instance==i)c.text(254,y+6,tr("Active","Aktiv"),lime);
        }
        c.button(10,172,146,18,tr("R Versions","R Versionen"));
        c.button(164,172,146,18,tr("SELECT Remove","SELECT Entfernen"));
        const bool present=focus>=0&&focus<int(instance_count)&&instance_present[unsigned(focus)];
        c.button(10,192,146,35,present?tr("A Select","A Wählen"):tr("A Create","A Erstellen"),false,true);
        c.button(164,192,146,35,present?tr("X Rename","X Umbenennen"):tr("X Duplicate","X Kopieren"));
        if(!notice.empty())c.center(160,230,cut(notice,49),gold);
        break;
    }
    case P::delete_instance_confirm:{
        heading(tr("REMOVE PROFILE","PROFIL ENTFERNEN"));
        c.center(160,60,tr("Remove this profile?","Profil entfernen?"),white,2);
        if(focus>=0&&focus<int(instance_count))c.center(160,91,cut(instance_names[unsigned(focus)],46),gold);
        c.center(160,116,tr("Local files are kept for recovery.","Dateien bleiben zur Wiederherstellung."),muted);
        c.center(160,136,tr("Your account is not affected.","Dein Konto bleibt erhalten."),muted);
        c.button(10,185,146,40,tr("B Cancel","B Abbruch"));
        c.button(164,185,146,40,tr("A Remove","A Entfernen"),false,true);
        break;
    }
    case P::remove_server:{
        heading(tr("REMOVE SERVER","SERVER ENTFERNEN"));
        c.center(160,65,"Remove this saved server?",white,2);
        c.center(160,100,cut(server_display_name(editor.draft()),46),gold);
        c.center(160,120,"Only the local server entry is removed.",muted);
        c.center(160,139,"Your account and server world are unchanged.",muted);
        c.button(10,185,146,40,"B Cancel");
        c.button(164,185,146,40,"A Remove");
        break;
    }
    case P::keyboard:case P::store_search:case P::instance_rename:case P::version_search:case P::server_rename:{
        const bool version_search=page==P::version_search,server_rename=page==P::server_rename;
        const bool search=page==P::store_search||version_search,rename=page==P::instance_rename||server_rename;
        const auto label=server_rename?tr("SERVER NAME","SERVERNAME"):rename?tr("PROFILE NAME","PROFILNAME"):version_search?tr("VERSION SEARCH","VERSIONSSUCHE"):search?tr("MODRINTH SEARCH","MODRINTH SUCHE"):tr("SERVER ADDRESS","SERVERADRESSE");
        const auto prompt=rename?tr("Enter a name","Namen eingeben"):version_search?tr("Enter a version or leave blank","Version eingeben oder leer lassen"):search?tr("Enter mod or pack name","Mod- oder Paketname"):"play.example.org:25565";
        draw_touch_keyboard(lower,keyboard,language,false,label,prompt,notice);break;
    }
    case P::settings:{
        heading(tr("SETTINGS","OPTIONEN"));
        c.button(176,5,52,25,tr("Log","Log"));
        c.button(232,5,80,25,"Update");
        auto& p=controls.input;
        const char* names[]={tr("Circle Pad deadzone","Circle Pad Totzone"),tr("Horizontal speed","Kamera horizontal"),tr("Vertical speed","Kamera vertikal"),tr("Invert vertical look","Vertikal umkehren"),tr("Swap jump / sneak","Sprung/Ducken tauschen"),tr("Master volume","Lautstärke")};
        const std::string values[]={std::to_string(p.deadzone),std::to_string(int(p.yaw_rate)),std::to_string(int(p.pitch_rate)),p.invert_y?tr("On","An"):tr("Off","Aus"),p.swap_jump_sneak?tr("On","An"):tr("Off","Aus"),std::to_string(controls.volume)+"%"};
        for(int i=0;i<6;i++){
            int y=36+i*24;
            c.box(10,y,300,22,focus==i?0x304736:tile);
            if(focus==i)c.box(10,y,3,22,lime);
            c.text(18,y+10,names[i]);
            c.text(172,y+10,"<",lime);c.center(232,y+10,values[i]);c.text(289,y+10,">",lime);
        }
        c.button(10,190,102,36,p.layout.tr("R Controls","R Steuerung"));c.button(120,190,100,36,p.layout.tr("Y Save","Y Speichern"),false,true);c.button(224,190,86,36,p.layout.tr("ZL Online","ZL Online"));
        c.center(160,180,p.layout.tr("SELECT Deutsch / X Reset","SELECT English / X Reset"),muted);
        break;
    }
    case P::connection_error:{
        heading(tr("CONNECTION ENDED","VERBINDUNG BEENDET"));
        const auto lines=connection_error_lines();
        for(size_t i=connection_error_offset;i<std::min(lines.size(),connection_error_offset+18);++i){
            const int y=36+int(i-connection_error_offset)*8;
            if(i%2)c.box(4,y,312,8,tile);
            c.text(8,y,lines[i],i==0&&!connection_error_endpoint.empty()?lime:white);
        }
        c.center(160,184,tr("Server / connection details","Server- / Verbindungsdetails"),muted);
        c.button(0,200,94,34,tr("B Servers","B Server"));
        c.button(96,200,50,34,"<",false,connection_error_offset>0);
        c.button(148,200,50,34,">",false,connection_error_offset+18<lines.size());
        c.button(200,200,120,34,tr("A Retry","A Erneut"),false,connection_retry_available);break;
    }
    case P::online_preferences:{
        heading(tr("ONLINE OPTIONS","ONLINE OPTIONEN"));const auto& prefs=controls.online;
        const char* names[]={tr("Requested distance","Server-Sichtweite"),tr("Chat messages","Chat-Nachrichten"),tr("Chat colors","Chat-Farben"),tr("Main hand","Haupthand"),tr("Particles","Partikel"),tr("Skin layers","Skin-Ebenen"),tr("Text filtering","Textfilter"),tr("Player listing","Spielerliste")};
        const char* chat[]={tr("All","Alle"),tr("Commands","Befehle"),tr("Hidden","Aus")};
        const char* particles[]={tr("All","Alle"),tr("Reduced","Reduziert"),tr("Minimal","Minimal")};
        const std::string values[]={std::to_string(prefs.server_distance)+tr(" chunks"," Chunks"),chat[std::min<unsigned>(2,prefs.chat_visibility)],prefs.chat_colors?tr("On","An"):tr("Off","Aus"),prefs.main_hand?tr("Right","Rechts"):tr("Left","Links"),particles[std::min<unsigned>(2,prefs.particles)],tr("Edit >","Bearbeiten >"),prefs.text_filtering?tr("On","An"):tr("Off","Aus"),prefs.allows_listing?tr("On","An"):tr("Off","Aus")};
        for(int i=0;i<8;++i){const int y=36+i*18;c.box(10,y,300,17,focus==i?0x304736:tile);c.text(18,y+5,names[i]);
            c.text(166,y+5,"<",lime);c.center(232,y+5,values[i]);c.text(296,y+5,">",lime);}
        c.center(160,182,tr("Server request; nearby native detail stays 4.","Server-Anfrage; native Nahsicht bleibt 4."),muted);
        c.center(160,191,tr("Applied on the next connection.","Gilt ab der nächsten Verbindung."),muted);
        c.button(10,200,126,34,tr("X Default","X Standard"));c.button(144,200,166,34,tr("Y Save","Y Speichern"),false,true);break;
    }
    case P::skin_parts:{
        heading(tr("SKIN LAYERS","SKIN-EBENEN"));
        const char* names[]={tr("Cape","Umhang"),tr("Jacket","Jacke"),tr("Left sleeve","Linker Ärmel"),tr("Right sleeve","Rechter Ärmel"),tr("Left trouser","Linkes Hosenbein"),tr("Right trouser","Rechtes Hosenbein"),tr("Hat layer","Kopf-Ebene")};
        for(int i=0;i<7;++i){const int y=36+i*20;const bool on=controls.online.skin_parts&(1u<<i);c.box(10,y,300,19,focus==i?0x304736:tile);c.text(18,y+5,names[i]);c.text(248,y+5,on?tr("On","An"):tr("Off","Aus"),on?lime:muted);}
        c.center(160,178,tr("Sent with server client preferences.","Wird als Server-Client-Einstellung gesendet."),muted);
        c.button(10,190,126,36,tr("X Default","X Standard"));c.button(144,190,166,36,tr("Y Save","Y Speichern"),false,true);break;
    }
    case P::bindings:{
        const auto& layout=controls.input.layout;
        heading(layout.tr("CONTROLS","STEUERUNG"));
        c.button(232,5,80,25,layout.tr("ZL Keys","ZL Tasten"));
        const unsigned base=binding_selected/6*6;
        for(unsigned i=base;i<std::min<unsigned>(13,base+6);++i){
            const int y=36+20*int(i-base);
            c.box(10,y,300,19,i==binding_selected?0x304736:tile);
            const auto action=controls.input.swap_jump_sneak&&i<2?1-i:i;
            c.text(18,y+6,layout.german?action_names_de[action]:action_names[action],white);
            c.text(218,y+6,button_names[layout.bindings[i]],lime);
        }
        c.button(10,160,146,25,layout.tr("A Next key","A Taste ändern"));
        c.button(164,160,146,25,layout.tr("X Default","X Standard"));
        c.button(10,190,96,35,layout.tr("R Touch","R Touch"));
        c.button(110,190,98,35,layout.sprint_toggle?layout.tr("Run toggle","Sprint Wechsel"):layout.tr("Run hold","Sprint halten"));
        c.button(212,190,98,35,layout.sneak_toggle?layout.tr("Sneak toggle","Ducken Wechsel"):layout.tr("Sneak hold","Ducken halten"));
        c.center(160,230,layout.tr("B Return / Up-Down Select","B Zurück / Hoch-Runter wählen"),muted);
        break;
    }
    case P::extension_key_picker:{
        heading(tr("CHOOSE KEY","TASTE WÄHLEN"));c.button(232,5,80,25,key_picker_extra?tr("Y Letters","Y Buchstaben"):tr("Y More","Y Mehr"));
        auto paint=[&](const auto& keys){for(const auto& key:keys){const auto r=key.rect;c.button(r.x,r.y,r.w,r.h,key.label,key_picker_usage==key.usage);}};
        if(key_picker_extra)paint(extension_extra_keys);else paint(extension_keys);
        c.text(6,215,std::string(extension_key_label(key_picker_usage))+" #"+std::to_string(key_picker_usage),lime);
        c.button(170,207,140,28,tr("A Choose","A Wählen"),false,true);break;
    }
    case P::native_module_bindings:{
        heading(tr("NATIVE ACTION KEYS","NATIVE AKTIONSTASTEN"));
        const auto rows=native_binding_rows();const size_t selected=rows.empty()?0:std::min(native_binding_selected,rows.size()-1),base=selected/5*5;
        for(size_t i=base;i<std::min(rows.size(),base+5);++i){const auto& row=rows[i];const int y=36+25*int(i-base);
            c.box(10,y,300,24,i==selected?0x304736:tile);
            c.text(18,y+4,cut(row.label,32),row.assignable?white:muted);
            c.text(18,y+15,cut(row.assignable?row.module:row.module+tr(" / action missing"," / Aktion fehlt"),36),row.assignable?muted:gold);
            c.text(235,y+4,row.usage?std::string(extension_key_label(row.usage))+" #"+std::to_string(row.usage):tr("Unbound","Unbelegt"),row.usage?lime:muted);
        }
        if(rows.empty())c.center(160,94,tr("No compiled native actions registered","Keine nativen Aktionen registriert"),gold);
        c.button(10,161,92,20,"<");c.button(218,161,92,20,">");
        c.button(104,161,112,20,std::string(extension_key_label(native_binding_usage))+" #"+std::to_string(native_binding_usage),false,!rows.empty()&&rows[selected].assignable);
        c.center(160,183,cut(notice.empty()?tr("Custom keyboard only; physical controls unchanged","Nur Zusatztastatur; Steuerung unverändert"):notice,49),gold);
        c.button(10,194,96,34,tr("A Assign","A Belegen"),false,!rows.empty()&&rows[selected].assignable);
        c.button(112,194,96,34,tr("X Remove","X Entfernen"),false,!rows.empty()&&rows[selected].usage);
        c.button(214,194,96,34,tr("Y Save","Y Speichern"),false,native_binding_changed());break;
    }
    case P::extension_bindings:{
        const auto& layout=controls.input.layout;
        heading(layout.tr("LOCAL MOD KEYS","MOD TASTEN"));
        c.button(232,5,80,25,layout.tr("Native","Nativ"));
        const unsigned base=extension_selected/6*6;
        for(unsigned i=base;i<std::min<unsigned>(layout.extension_shortcuts.size(),base+6);++i){
            const int y=36+20*int(i-base);const auto usage=layout.extension_shortcuts[i];
            c.box(10,y,300,19,i==extension_selected?0x304736:tile);
            c.text(18,y+6,std::string(layout.tr("Shortcut ","Kurztaste "))+std::to_string(i+1));
            c.text(230,y+6,std::string(extension_key_label(usage))+" / "+std::to_string(usage),lime);
        }
        c.center(160,166,layout.tr("Only enabled native extensions receive keys.","Nur aktive native Erweiterungen erhalten Tasten."),muted);
        c.center(160,178,layout.tr("Not Java mod execution.","Keine Java-Mod-Ausführung."),gold);
        c.button(10,192,146,35,layout.tr("Y Pick key","Y Taste wählen"));c.button(164,192,146,35,layout.tr("X Default","X Standard"));break;
    }
    case P::touch_layout:{
        const auto& layout=controls.input.layout;
        heading(layout.tr("TOUCH LAYOUT","TOUCH-STEUERUNG"));
        c.box(0,32,320,120,ink);
        c.box(0,96,160,56,0x444444);
        c.box(264,128,48,23,0x444444);
        for(unsigned i=0;i<layout.touch.size();++i){
            auto r=layout.touch[i];
            c.button(r.x,r.y+32,r.w,r.h,layout.german?touch_names_de[i]:touch_names[i],i==touch_selected);
        }
        c.center(160,162,touch_resize?layout.tr("Drag to resize selected control","Ziehen: Größe ändern"):layout.tr("Drag to reposition control","Ziehen: Position ändern"),lime);
        c.center(160,176,layout.tr("Y Select / D-pad adjust by 2 pixels","Y Wählen / Steuerkreuz: 2 Pixel"),muted);
        c.center(160,190,layout.tr("Menu, item and chat areas stay clear","Menü und Chat bleiben frei"),muted);
        c.button(10,204,98,30,layout.tr("B Return","B Zurück"));
        c.button(112,204,96,30,layout.tr("X Reset","X Standard"));
        c.button(212,204,98,30,touch_resize?layout.tr("Move","Verschieben"):layout.tr("Resize","Größe"));break;
    }
    case P::help:heading(tr("CONTROLS","STEUERUNG"));guide(c,40,controls.input);break;
    case P::connecting:
        cube(c,140,43,4);c.center(160,100,tr("CONNECTING","VERBINDEN"),white,2);
        if(current())c.center(160,126,cut(endpoint(*current()),46),muted);
        if(!notice.empty()){const auto phase=ui_safe_line(notice,50);c.center(160,150,ui_prefix(phase,41),white);const size_t done=ui_prefix(phase,41).size();if(done<phase.size())c.center(160,162,cut(phase.substr(done),41),muted);}
        else c.center(160,150,tr("Waiting for server","Warte auf Server"),white);
        c.button(12,188,296,36,tr("B Cancel","B Abbrechen"));break;
    }
}
void draw_touch_keyboard(uint16_t* lower,const TouchKeyboard& keyboard,const ControlLayout& layout,bool actions_available,
                         std::string_view heading,std::string_view prompt,std::string_view footer_notice){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    const bool chat=keyboard.purpose()==KeyboardPurpose::chat;
    const bool rename=keyboard.purpose()==KeyboardPurpose::rename;
    const bool searching=keyboard.purpose()==KeyboardPurpose::search;
    const bool sign_line=keyboard.purpose()==KeyboardPurpose::sign_line;
    const bool book_page=keyboard.purpose()==KeyboardPurpose::book_page,book_title=keyboard.purpose()==KeyboardPurpose::book_title;
    c.box(0,0,320,16,ink);
    c.text(8,4,!heading.empty()?heading:std::string_view(chat?layout.tr("CHAT","CHAT"):searching?layout.tr("SEARCH RECIPES","REZEPTE SUCHEN"):sign_line?layout.tr("SIGN LINE","SCHILD-ZEILE"):book_page?layout.tr("BOOK PAGE","BUCH-SEITE"):book_title?layout.tr("BOOK TITLE","BUCH-TITEL"):rename?layout.tr("RENAME ITEM","GEGENSTAND UMBENENNEN"):layout.tr("SERVER ADDRESS","SERVER ADRESSE")),lime);
    c.text(260,4,layout.tr("B Cancel","B Zurück"),muted);
    if(chat){
        c.box(0,16,160,8,tile);c.box(160,16,160,8,edge);
        c.center(80,16,layout.tr("Y History","Y Verlauf"));
        c.center(240,16,layout.tr("R Suggest","R Vorschlag"));
    }
    c.box(4,26,312,51,ink);
    const auto& text=keyboard.text();const auto view=ui_text_viewport(text,keyboard.caret(),50,4);
    for(size_t row=view.first;row<std::min(view.first+4,view.lines.size());++row)c.text(9,29+int(row-view.first)*10,view.lines[row]);
    if(view.row>=view.first&&view.row<view.first+4)c.box(9+int(view.column)*6,28+int(view.row-view.first)*10,1,9,gold);
    if(text.empty())c.text(12,40,!prompt.empty()?prompt:std::string_view(chat?layout.tr("Enter chat or a command","Nachricht oder Befehl"):rename?layout.tr("Empty clears custom name","Leer entfernt eigenen Namen"):layout.tr("Enter text","Text eingeben")),muted);
    c.text(9,69,(sign_line||book_page||book_title||rename||chat)?std::to_string(ui_utf16_units(text))+(book_page?"/1024":book_title?"/32":rename?"/50":chat?"/256":"/384")+(view.first?layout.tr(" (scrolled)"," (gescrollt)"):""):std::to_string(text.size()),muted);
    if(chat&&actions_available)c.button(218,65,98,14,layout.tr("Actions","Aktionen"));
    for(int row=0;row<4;++row)for(int col=0;col<10;++col){
        const auto ch=keyboard.key_label_text(row,col);
        if(ch.empty())c.box(col*32,80+row*24,32,24,ink);
        else c.button(col*32,80+row*24,32,24,ch,false,false);
    }
    c.button(0,176,64,24,layout.tr("Shift","Gross"),keyboard.shifted());
    c.button(64,176,64,24,keyboard.accented()?"ABC":keyboard.symbols()?keyboard.supports_accents()?"ÄÖÜ":"ABC":"#+=");
    c.button(128,176,64,24,keyboard.purpose()==KeyboardPurpose::endpoint?"Port :":layout.tr("Space","Leer"));
    c.button(192,176,64,24,layout.tr("Delete","Lösch"));
    c.button(256,176,64,24,layout.tr("Done","Fertig"),false,true);
    c.button(0,204,74,34,"<");c.button(246,204,74,34,">");
    if(book_page)c.button(76,204,168,34,layout.tr("Y New line","Y Neue Zeile"));
    else if(footer_notice.empty())c.center(160,214,layout.tr("A Done / B Cancel","A Fertig / B Abbruch"),muted);
    else{const auto first=ui_prefix(footer_notice,26);c.center(160,209,first,gold);if(footer_notice.size()>first.size())c.center(160,220,ui_ellipsize(footer_notice.substr(first.size()),26),gold);}
}
void draw_sign_editor(uint16_t* lower,const SignEditorUi& ui,const ControlLayout& layout){
    if(!lower||!ui.visible)return;
    if(ui.keyboard.state()==KeyboardState::editing){draw_touch_keyboard(lower,ui.keyboard,layout);return;}
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,5,ui.confirm?layout.tr("REVIEW SIGN","SCHILD PRÜFEN"):ui.front?layout.tr("EDIT SIGN FRONT","SCHILD VORDERSEITE"):layout.tr("EDIT SIGN BACK","SCHILD RÜCKSEITE"),white,2);
    c.text(8,21,std::to_string(ui.x)+" / "+std::to_string(ui.y)+" / "+std::to_string(ui.z)+(ui.front?layout.tr("  Front","  Vorderseite"):layout.tr("  Back","  Rückseite")),muted);
    for(size_t i=0;i<ui.draft.size();++i){
        const int y=36+31*int(i);const bool changed=ui.original[i]!=ui.draft[i];
        c.box(10,y,300,30,i==ui.selected?0x826035:0x5c4832);
        if(changed)c.box(10,y,3,30,lime);
        c.text(18,y+4,layout.tr("Line ","Zeile ")+std::to_string(i+1)+(changed?layout.tr(" - draft"," - Entwurf"):""),gold);
        const auto preview=ui.preview(i);
        c.text(18,y+16,preview.empty()?layout.tr("(blank)","(leer)"):preview,white);
        if(!ui.confirm)c.button(246,y+2,61,25,layout.tr("Edit","Ändern"),false,ui.editable);
    }
    if(!ui.note.empty())c.center(160,160,cut(ui.note,49),gold);
    c.button(10,168,60,28,"<",false,ui.offset>0);
    c.button(74,168,60,28,">",false,ui_length(ui.draft[ui.selected])>ui.offset+36);
    if(!ui.confirm){
        c.button(138,168,84,28,layout.tr("X Clear","X Leeren"),false,ui.editable);
        c.button(228,168,82,28,layout.tr("Y Edit","Y Ändern"),false,ui.editable);
    }else c.center(223,180,layout.tr("Only Save sends to server.","Nur Speichern sendet."),muted);
    c.button(0,200,154,40,ui.confirm?layout.tr("B Back","B Zurück"):layout.tr("B Cancel","B Abbrechen"));
    c.button(158,200,162,40,ui.confirm?layout.tr("A Save sign","A Schild speichern"):layout.tr("A Review sign","A Schild prüfen"),false,ui.can_submit());
}
void draw_conduct_review(uint16_t* lower,const ConductReviewUi& ui,const ControlLayout& layout){
    if(!lower||!ui.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,5,layout.tr("SERVER RULES","SERVER-REGELN"),white,2);
    c.text(8,21,layout.tr("Read all pages before deciding.","Vor der Entscheidung alle Seiten lesen."),muted);
    if(ui.confirm){
        c.center(160,63,layout.tr("Accept these server rules?","Diese Server-Regeln akzeptieren?"),white);
        c.center(160,99,layout.tr("You are agreeing to the server's terms.","Du stimmst den Server-Bedingungen zu."),gold);
        c.center(160,121,layout.tr("Choose Accept only if you agree.","Nur akzeptieren, wenn du zustimmst."),muted);
        c.button(0,200,154,40,layout.tr("B Cancel","B Abbrechen"));
        c.button(158,200,162,40,layout.tr("A Accept rules","A Regeln akzeptieren"),false,ui.can_review());return;
    }
    const size_t base=ui.page*ConductReviewUi::visible_lines;
    for(size_t i=base;i<std::min(ui.lines.size(),base+ConductReviewUi::visible_lines);++i){
        const int y=36+int(i-base)*8;if(i%2)c.box(4,y,312,8,0x263039);
        c.text(8,y,ui.lines[i]);
    }
    if(ui.lines.empty())c.center(160,88,layout.tr("Rules cannot be displayed.","Regeln können nicht angezeigt werden."),gold);
    c.center(160,181,layout.tr("Page ","Seite ")+std::to_string(ui.page+1)+"/"+std::to_string(ui.page_count()),lime);
    if(!ui.note.empty())c.center(160,191,cut(ui.note,49),gold);
    c.button(0,200,79,40,layout.tr("< Prev","< Zurück"),false,ui.page>0);
    c.button(80,200,79,40,layout.tr("Next >","Weiter >"),false,ui.page+1<ui.page_count());
    c.button(160,200,79,40,layout.tr("B Decline","B Ablehnen"));
    c.button(240,200,80,40,layout.tr("A Review","A Prüfen"),false,ui.can_review());
}
void draw_server_notice_dialog(uint16_t* lower,const ServerNoticeDialogUi& ui,const ControlLayout& layout){
    if(!lower||!ui.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,5,layout.tr("SERVER NOTICE","SERVER-HINWEIS"),white,2);
    c.text(8,21,ui.supported?layout.tr("Read-only; no commands or links","Nur lesen; keine Befehle oder Links"):layout.tr("Unsupported dialog; no action sent","Dialog nicht unterstützt; keine Aktion"),muted);
    const auto& text=ui.text;const size_t base=text.page*ConductReviewUi::visible_lines;
    for(size_t i=base;i<std::min(text.lines.size(),base+ConductReviewUi::visible_lines);++i){const int y=36+int(i-base)*8;if(i%2)c.box(4,y,312,8,0x263039);c.text(8,y,text.lines[i]);}
    c.center(160,181,layout.tr("Page ","Seite ")+std::to_string(text.page+1)+"/"+std::to_string(text.page_count()),lime);
    if(!text.displayable)c.center(160,191,layout.tr("Some characters shown as code points","Zeichen teilweise als Codepunkte"),gold);
    c.button(0,200,79,40,layout.tr("< Prev","< Zurück"),false,text.page>0);
    c.button(80,200,79,40,layout.tr("Next >","Weiter >"),false,text.page+1<text.page_count());
    c.button(160,200,79,40,ui.close_allowed?layout.tr("A Close","A Schließen"):layout.tr("B Back","B Zurück"),false,ui.close_allowed||ui.escape_allowed);
    c.button(240,200,80,40,layout.tr("Disconnect","Trennen"));
}
void draw_transfer_prompt(uint16_t* lower,const TransferPromptUi& ui,const ControlLayout& layout){
    if(!lower||!ui.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("SERVER TRANSFER","SERVER-WECHSEL"),white,2);
    c.text(8,21,layout.tr("The current server offers a different server.","Der aktuelle Server bietet einen anderen Server an."),muted);
    c.box(5,35,310,88,tile);
    const auto host=endpoint_text(ui.destination);
    for(size_t i=0,line=0;i<host.size()&&line<7;i+=48,++line)c.text(13,42+int(line)*10,std::string_view(host).substr(i,48),white);
    c.button(8,133,304,41,ui.standard_world?layout.tr("X Standard Java world data","X Standard-Java-Weltdaten"):layout.tr("X Custom / unknown world data","X Eigene / unbekannte Weltdaten"),ui.standard_world);
    c.center(160,180,ui.choice==TransferPromptChoice::approve?layout.tr("Waiting for graphics...","Warte auf Grafik..."):layout.tr("Only continue if you trust this server.","Nur fortfahren, wenn du dem Server vertraust."),gold);
    c.button(0,200,150,40,layout.tr("B Decline","B Ablehnen"));
    c.button(154,200,166,40,layout.tr("A Connect","A Verbinden"),false,ui.choice==TransferPromptChoice::none);
}
void draw_chat_actions(uint16_t* lower,const ChatActionUi& ui,const ChatActionUi::Records& records,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("CHAT ACTIONS","CHAT AKTIONEN"),lime,2);
    auto label=[&](ChatActionKind779 kind){
        switch(kind){
        case ChatActionKind779::suggest_command:return layout.tr("Suggest command","Befehl vorschlagen");
        case ChatActionKind779::run_command:return layout.tr("Run command","Befehl ausführen");
        case ChatActionKind779::open_url:return layout.tr("Show link","Link anzeigen");
        case ChatActionKind779::copy_text:return layout.tr("Show text","Text anzeigen");
        }
        return "";
    };
    if(ui.page==ChatActionPage::messages||ui.page==ChatActionPage::actions){
        const auto* record=ui.current(records);
        size_t count=ui.page==ChatActionPage::messages?records.size():record?record->actions.size():0;
        for(size_t row=ui.base();row<std::min(count,ui.base()+ChatActionUi::page_size);++row){
            const int y=32+24*int(row-ui.base());
            const bool chosen=row==(ui.page==ChatActionPage::messages?ui.message_index:ui.action_index);
            c.box(8,y,304,23,chosen?green:tile);
            if(ui.page==ChatActionPage::messages){
                if(auto* r=ui.message(records,row)){c.text(15,y+4,cut(r->message,48));c.text(15,y+15,std::to_string(r->actions.size())+layout.tr(" actions"," Aktionen"),muted);}
            }else if(record){
                const auto& a=record->actions[row];c.text(15,y+4,label(a.kind),white);
                c.text(15,y+15,cut(a.label.empty()?a.value:a.label,48),muted);
            }
        }
        c.button(8,176,146,16,layout.tr("< Previous","< Zurück"));
        c.button(164,176,146,16,layout.tr("Next >","Weiter >"));
    }else if(auto* a=ui.action(records)){
        const bool command=ui.page==ChatActionPage::confirm;
        c.center(160,42,command?layout.tr("Send this command?","Diesen Befehl senden?"):label(a->kind),white,2);
        c.text(12,65,command?layout.tr("This sends a request to the current server.","Sendet einen Befehl an den aktuellen Server."):layout.tr("Shown locally. Nothing is opened or sent.","Nur lokal. Nichts wird geöffnet oder gesendet."),gold);
        size_t pos=0;int y=84;
        while(pos<a->value.size()&&y<182){
            const auto part=ui_prefix(std::string_view(a->value).substr(pos),48);
            if(part.empty())break;
            c.text(12,y,part);pos+=part.size();y+=12;
        }
    }
    c.button(10,192,146,43,layout.tr("B Back","B Zurück"));
    c.button(164,192,146,43,ui.page==ChatActionPage::confirm?layout.tr("A Send command","A Befehl senden"):ui.page==ChatActionPage::value?layout.tr("A Return","A Zurück"):layout.tr("A Select","A Wählen"),false,true);
}
void draw_extension_keyboard(uint16_t* lower,const ExtensionKeyboard& keyboard,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("MOD KEYS","MOD TASTEN"),white,2);
    c.text(8,21,layout.tr("Native extensions","Native Erweiterungen"),muted);
    if(!keyboard.quick)c.button(166,0,74,30,keyboard.extra?layout.tr("Letters","Buchstaben"):layout.tr("More","Mehr"));
    c.button(244,0,76,30,layout.tr("Return","Zurück"));
    if(keyboard.quick){
        for(unsigned i=0;i<layout.extension_shortcuts.size();++i){
            const auto r=shortcut_rect(i);const auto usage=layout.extension_shortcuts[i];
            c.button(r.x,r.y,r.w,r.h,std::to_string(i+1)+": "+extension_key_label(usage),keyboard.captured==usage);
        }
    }else{
        auto draw_keys=[&](const auto& keys){for(auto key:keys){const auto r=key.rect;c.button(r.x,r.y,r.w,r.h,key.label,keyboard.captured==key.usage);}};
        if(keyboard.extra)draw_keys(extension_extra_keys);else draw_keys(extension_keys);
    }
    c.button(0,207,80,30,"Shift",keyboard.modifiers&2);
    c.button(80,207,80,30,"Ctrl",keyboard.modifiers&1);
    c.button(160,207,80,30,"Alt",keyboard.modifiers&4);
    c.button(240,207,80,30,keyboard.quick?layout.tr("Keys","Tasten"):layout.tr("Quick","Kurz"));
}
void draw_multiplayer_panel(uint16_t* lower,const MultiplayerPanelView& view,const ControlLayout& layout){
    if(!lower||view.tab>2)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,24,ink);c.text(8,1,layout.tr("SERVER INFORMATION","SERVER INFORMATION"),lime);
    const char* tabs[]={layout.tr("Players","Spieler"),layout.tr("Scores","Punkte"),layout.tr("Bosses","Bosse"),layout.tr("Status","Status"),layout.tr("Links","Links")};
    for(int i=0;i<5;++i){c.box(i*64,8,64,16,unsigned(i)==view.tab?green:tile);c.center(i*64+32,12,tabs[i]);}
    c.text(8,28,cut(view.tab==0?layout.tr("Listed players","Gelistete Spieler"):view.tab==1?view.title:layout.tr("Boss bars","Bossleisten"),36),white);
    c.text(246,28,std::to_string(view.total),muted);
    if(view.tab==0){
        c.text(8,40,cut(view.header,49),muted);
        for(size_t i=0;i<view.rows.size()&&i<7;++i){const auto& row=view.rows[i];const int y=50+18*int(i);c.box(8,y,304,17,tile);c.text(15,y+5,cut(row.label,35),white);c.center(276,y+5,cut(row.value,10),lime);}
        if(!view.footer.empty())c.text(8,181,cut(view.footer,49),muted);
    }else if(view.tab==1){
        for(size_t i=0;i<view.rows.size()&&i<7;++i){const auto& row=view.rows[i];const int y=43+21*int(i);c.box(8,y,304,20,tile);c.text(15,y+6,cut(row.label,row.value.empty()?47:32),white);if(!row.value.empty())c.center(270,y+6,cut(row.value,14),lime);}
    }else{
        const Color bars[]={0xf28ac9,0x569bff,0xf56b60,0x8abe49,0xf4dd52,0xc17af3,white};
        for(size_t i=0;i<view.rows.size()&&i<5;++i){const auto& row=view.rows[i];const int y=42+30*int(i);const auto color=bars[std::min<unsigned>(row.color,6)];
            c.box(8,y,304,28,tile);c.text(15,y+4,cut(row.label,39),white);c.center(280,y+4,row.value,muted);c.box(16,y+17,288,6,ink);
            if(row.value!="--")c.box(16,y+17,int(288*std::clamp(row.progress,0.f,1.f)),6,color);
            const unsigned segments[]={1,6,10,12,20};if(row.style<5)for(unsigned j=1;j<segments[row.style];++j)c.box(16+int(j*288/segments[row.style]),y+17,1,6,ink);
        }
    }
    if(view.rows.empty())c.center(160,105,view.tab==0?layout.tr("No listed players observed","Keine gelisteten Spieler beobachtet"):view.tab==1?layout.tr("No sidebar objective observed","Keine Seitenanzeige beobachtet"):layout.tr("No boss bars observed","Keine Bossleisten beobachtet"),muted);
    c.button(0,200,108,38,layout.tr("Earlier","Zurück"),false,view.offset>0);c.button(108,200,108,38,layout.tr("More","Weiter"),false,view.offset+view.rows.size()<view.total);c.button(216,200,104,38,layout.tr("Close","Schliessen"),false,true);
}
void draw_text_modal(uint16_t* lower,std::string_view source,TextModal type,const ControlLayout& layout,unsigned tab){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    c.box(0,0,320,24,ink);
    c.text(8,1,type==TextModal::chat_history?layout.tr("CHAT HISTORY","CHATVERLAUF"):type==TextModal::suggestions?layout.tr("COMMAND SUGGESTIONS","BEFEHLSVORSCHLÄGE"):layout.tr("SERVER INFORMATION","SERVER INFORMATION"),lime);
    if(type==TextModal::server_info){
        const char* tabs[]={layout.tr("Players","Spieler"),layout.tr("Scores","Punkte"),layout.tr("Bosses","Bosse"),layout.tr("Status","Status"),layout.tr("Links","Links")};
        for(int i=0;i<5;i++){c.box(i*64,8,64,16,unsigned(i)==tab?green:tile);c.center(i*64+32,12,tabs[i]);}
    }
    size_t pos=0;unsigned row=0;
    while(pos<source.size()&&row<25){
        size_t end=source.find('\n',pos);if(end==source.npos)end=source.size();
        if(row>=3&&row<25){
            auto line=ui_prefix(source.substr(pos,end-pos),50);const int y=int(row)*8;
            if(row%2)c.box(4,y,312,8,0x263039);
            if(!line.empty()&&line.front()=='>')c.box(4,y,312,8,green);
            c.text(8,y,line);
        }
        pos=end+1;++row;
    }
    if(type==TextModal::suggestions){
        c.button(8,208,304,27,layout.tr("B Back / tap a choice","B Zurück / Auswahl antippen"));
    }else{
        const bool history=type==TextModal::chat_history;
        c.button(0,200,108,38,history?layout.tr("Older","Älter"):layout.tr("Up","Hoch"));
        c.button(108,200,108,38,history?layout.tr("Newer","Neuer"):layout.tr("Down","Runter"));
        c.button(216,200,104,38,history?layout.tr("Compose","Schreiben"):layout.tr("Close","Schliessen"),false,true);
    }
}
void draw_player_status_modal(uint16_t* lower,const PlayerStatusUi& state,const ControlLayout& layout,UiEffectIcon effect_icon,void* effect_context){
    if(!lower)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,24,ink);c.text(8,1,layout.tr("PLAYER STATUS","SPIELERSTATUS"),lime);
    const char* tabs[]={layout.tr("Players","Spieler"),layout.tr("Scores","Punkte"),layout.tr("Bosses","Bosse"),layout.tr("Status","Status"),layout.tr("Links","Links")};
    for(int i=0;i<5;++i){c.box(i*64,8,64,16,i==3?green:tile);c.center(i*64+32,12,tabs[i]);}
    const auto val=[](double n){char buf[32]{};std::snprintf(buf,sizeof buf,"%.1f",n);return std::string(buf);};
    auto progress=[&](int x,int y,int w,double fraction,Color color){c.box(x,y,w,5,ink);if(std::isfinite(fraction))c.box(x+1,y+1,int((w-2)*std::clamp(fraction,0.,1.)),3,color);};
    const auto& v=state.vitals;
    if(v.known){
        c.sprite("sprites/hud/heart/full",6,27,10,10);c.text(19,28,layout.tr("Health ","Leben ")+val(v.health)+(state.max_health_known?" / "+val(state.max_health):" / ?"),white);
        if(state.max_health_known)progress(18,39,132,v.health/state.max_health,0xeb5155);
        c.sprite("sprites/hud/food_full",164,27,10,10);c.text(177,28,layout.tr("Food ","Hunger ")+std::to_string(v.food)+" / 20",white);progress(176,39,136,double(v.food)/20,0xf0af52);
        c.text(176,46,layout.tr("Saturation ","Sättigung ")+val(v.saturation),muted);
    }else c.center(160,34,layout.tr("Waiting for player vitals","Warte auf Spielerwerte"),gold);
    c.sprite("sprites/hud/armor_full",6,56,10,10);c.text(19,57,layout.tr("Armor ","Rüstung ")+(state.armor_known?val(state.armor):"?"),white);
    if(state.armor_known)progress(18,68,132,state.armor/20.,0xc5d5e5);
    c.sprite("sprites/hud/air",164,56,10,10);c.text(177,57,layout.tr("Air ","Luft ")+(state.air_known?std::to_string(state.air)+" ticks":"?"),white);
    c.text(177,69,std::string(layout.tr("Flying ","Fliegen "))+(state.flying_known?(state.flying?layout.tr("yes","ja"):layout.tr("no","nein")):"?"),muted);
    if(v.experience_known){c.text(10,82,layout.tr("Level ","Stufe ")+std::to_string(v.experience_level),lime);progress(110,83,202,v.experience_progress,0x86d151);}
    else c.text(10,82,layout.tr("Experience not reported","Erfahrung nicht gemeldet"),muted);
    if(!state.version.empty())c.text(10,94,cut(layout.tr("Connected: ","Verbunden: ")+state.version+" ("+std::to_string(state.protocol)+")",49),muted);
    c.box(4,107,312,17,ink);c.text(9,112,layout.tr("STATUS EFFECTS","STATUSEFFEKTE"),lime);
    c.text(218,112,state.effects_observed?std::to_string(state.effects.size())+layout.tr(" reported"," gemeldet"):"?",muted);
    if(state.effects.empty())c.center(160,145,state.effects_observed?layout.tr("No effects reported","Keine Effekte gemeldet"):layout.tr("No effect data yet","Noch keine Effektdaten"),muted);
    for(size_t n=state.scroll;n<std::min(state.effects.size(),state.scroll+PlayerStatusUi::effects_per_page);++n){const auto& effect=state.effects[n];const int y=126+int(n-state.scroll)*14;
        if(n%2)c.box(4,y-1,312,14,tile);
        // Exact observed resource name only. If owner art is absent or not
        // recognized, retain the readable text rather than guessing an icon.
        const bool art=effect_icon&&effect_icon(effect_context,effect.name,8,y,12,lower);
        c.text(art?24:8,y+3,cut(effect.name,art?27:30),white);
        c.text(198,y+3,"Lv "+std::to_string(uint64_t(effect.amplifier)+1),lime);
        c.text(248,y+3,effect.reported_ticks<0?layout.tr("Infinite","Unendlich"):std::to_string(effect.reported_ticks/20)+"s",gold);
    }
    c.button(0,200,108,38,layout.tr("Up","Hoch"),false,state.scroll>0);
    c.button(108,200,108,38,layout.tr("Down","Runter"),false,state.scroll+PlayerStatusUi::effects_per_page<state.effects.size());
    c.button(216,200,104,38,layout.tr("Close","Schließen"),false,true);
}
void draw_death_screen(uint16_t* lower,std::string_view note,const ControlLayout& layout,const DeathNoticeUi* death){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,0x261a21);
    c.box(5,5,310,230,0x39212c);
    c.center(160,20,layout.tr("YOU DIED","DU BIST TOT"),0xffb3b0,3);
    c.center(160,49,layout.tr("Continue on the server","Auf dem Server weiterspielen"),white);
    // Existing input owner accepts y=72..127 for the respawn command.
    c.button(10,72,300,56,layout.tr("A Respawn","A Wiederbeleben"),false,true);
    if(death&&!death->lines.empty()){
        for(size_t i=death->scroll;i<std::min(death->lines.size(),death->scroll+DeathNoticeUi::visible_lines);++i)
            c.center(160,136+int(i-death->scroll)*9,death->lines[i],white);
    }else c.center(160,145,layout.tr("Awaiting server death message","Warte auf Todesmeldung des Servers"),muted);
    c.center(160,185,cut(std::string(note),49),gold);
    if(death&&death->lines.size()>DeathNoticeUi::visible_lines){
        c.button(10,203,146,29,layout.tr("Earlier text","Text zurück"),false,death->scroll>0);
        c.button(164,203,146,29,layout.tr("More text","Weiterer Text"),false,death->scroll+DeathNoticeUi::visible_lines<death->lines.size());
    }else c.center(160,218,layout.tr("Server-confirmed respawn","Wiederbelebung durch Server"),muted);
}
void draw_sleep_screen(uint16_t* lower,bool pending,std::string_view note,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,0x151d34);c.box(6,6,308,228,0x202c48);
    // Independently authored bed silhouette, not a copied game texture.
    c.box(110,44,100,54,0x70442d);c.box(114,45,92,42,0xba3440);c.box(114,45,25,42,0xeee9d9);
    c.box(110,92,100,6,0x895d43);c.box(114,98,8,12,0x896046);c.box(198,98,8,12,0x896046);
    c.center(160,20,layout.tr("SLEEPING","SCHLAFEN"),white,3);
    c.center(160,120,pending?layout.tr("Wake requested","Aufstehen angefordert"):layout.tr("The server controls sleep","Der Server steuert den Schlaf"),lime);
    c.center(160,138,pending?layout.tr("Wait for the server","Warte auf den Server"):layout.tr("You can leave the bed or chat","Du kannst aufstehen oder chatten"),muted);
    if(!note.empty())c.center(160,158,ui_ellipsize(note,49),gold);
    const auto w=SleepUi::wake_button,ch=SleepUi::chat_button;
    c.button(w.x,w.y,w.w,w.h,pending?layout.tr("Waiting...","Warte..."):layout.tr("A Leave bed","A Aufstehen"),false,!pending);
    c.button(ch.x,ch.y,ch.w,ch.h,layout.tr("X Chat","X Chat"));
}
void draw_loading_screen(uint16_t* lower,size_t columns,size_t expected,std::string_view note,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    cube(c,140,26,4);c.center(160,84,layout.tr("LOADING WORLD","WELT WIRD GELADEN"),white,2);
    c.box(24,118,272,18,ink);
    if(expected)c.box(26,120,int(268ull*std::min(columns,expected)/expected),14,green);
    c.center(160,144,expected?std::to_string(columns)+"/"+std::to_string(expected)+layout.tr(" chunks"," Chunks"):layout.tr("Waiting for world","Warte auf Welt"),lime);
    c.center(160,168,cut(std::string(note),49),muted);
    c.center(160,222,layout.tr("START / Menu to cancel","START / Menü zum Abbruch"),muted);
}
void draw_session_menu(uint16_t* lower,const SessionMenu& session){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    const auto& layout=session.input().layout;
    auto tr=[&](const char* en,const char* de){return layout.tr(en,de);};
    c.box(0,0,320,30,ink);
    if(session.settings_open()){
        c.center(160,8,tr("GAME SETTINGS","SPIELEINSTELLUNGEN"),white,2);
        const auto& p=session.input();
        const std::string names[]={tr("Deadzone","Totzone"),tr("Camera yaw","Kamera horizontal"),tr("Camera pitch","Kamera vertikal"),tr("Invert Y","Y umkehren"),tr("Swap jump/sneak","Sprung/Ducken"),tr("Volume","Lautstärke")};
        const std::string values[]={std::to_string(p.deadzone),std::to_string(int(p.yaw_rate)),std::to_string(int(p.pitch_rate)),p.invert_y?"ON":"OFF",p.swap_jump_sneak?"ON":"OFF",std::to_string(session.volume())+"%"};
        for(int i=0;i<6;++i){
            int y=40+i*24;c.box(10,y,300,22,tile);c.text(18,y+7,names[i]);
            c.text(182,y+7,"<",lime);c.center(240,y+7,values[i],white);c.text(293,y+7,">",lime);
        }
        c.button(10,184,300,24,tr("Reset settings","Zurücksetzen"));
        c.button(10,208,300,32,tr("B Back / Save","B Zurück / Speichern"),false,true);return;
    }
    const auto phase=session.phase();
    if(phase==MenuSessionPhase::idle||phase==MenuSessionPhase::error){
        c.center(160,8,tr("MULTIPLAYER","MEHRSPIELER"),white,2);
        const auto& list=session.profiles();const size_t base=session.selection()/8*8;
        for(size_t i=base;i<std::min(list.size(),base+8);++i){
            int y=32+16*int(i-base);c.box(10,y,300,15,i==session.selection()?green:tile);
            c.text(18,y+4,cut(list[i].id,42),white);
        }
        if(list.empty())c.center(160,100,tr("No saved servers. X Add","Kein Server. X Hinzufügen"),muted);
        c.button(10,160,146,16,"< Prev");c.button(164,160,146,16,"Next >");
        c.button(10,184,300,24,tr("A Connect","A Verbinden"),false,true);
        c.button(10,208,300,32,tr("Settings","Einstellungen"));return;
    }
    if(phase==MenuSessionPhase::play){
        c.center(160,8,tr("GAME MENU","SPIELMENUE"),white,2);
        c.button(10,40,300,32,tr("Resume game","Weiterspielen"),false,true);
        c.button(10,82,300,30,tr("X Chat","X Chat"));
        c.button(10,116,300,30,tr("Y Reconnect","Y Neu verbinden"));
        c.center(160,160,cut(session.message(),49),muted);
        c.button(10,184,300,24,tr("Settings","Einstellungen"));
        c.button(10,208,300,32,tr("Disconnect","Trennen"));return;
    }
    if(phase==MenuSessionPhase::death){
        c.center(160,8,tr("YOU DIED","DU BIST TOT"),0xffb3b0,2);
        c.center(160,120,cut(session.message(),49),muted);
        c.button(0,208,160,32,tr("Respawn","Wiederbeleben"),false,true);
        c.button(160,208,160,32,tr("Disconnect","Trennen"));return;
    }
    draw_loading_screen(lower,session.columns(),session.expected(),session.message(),layout);
    c.button(10,208,300,32,tr("Cancel","Abbruch"));
}
namespace {
const char* const vanilla_item_names[]={
#include "vanilla_item_names.inc"
};
std::string item_name(const ItemStack& item){
    if(item.custom_name_length&&item.custom_name_length<=item.custom_name.size())
        return std::string(item.custom_name.data(),item.custom_name_length);
    if(item.item<sizeof(vanilla_item_names)/sizeof(vanilla_item_names[0]))return vanilla_item_names[item.item];
    return "Item";
}
void draw_stack(Canvas c,const ItemStack& item,bool known,int x,int y,int w,int h,UiItemIcon icon,void* context,uint32_t maximum=0,UiStackIcon stack_icon=nullptr){
    if(!known){c.center(x+w/2,y+h/2-3,"...",0x6a6a6a);return;}
    if(!item.count)return;
    const int ix=x+(w-16)/2,iy=y+std::max(0,(h-16)/2);
    if(h<16||!((stack_icon&&stack_icon(context,item,ix,iy,c.bottom))||(icon&&icon(context,item.item,ix,iy,c.bottom)))){
        auto name=item_name(item);
        c.center(x+w/2,y+std::max(1,h/2-4),cut(name,std::max(1,(w-4)/6)),0xf2f2f2);
    }
    if(maximum&&item.damage&&item.damage<=maximum&&w>=16&&h>=20){
        const unsigned remaining=maximum-item.damage;
        const int length=int((uint64_t(w-6)*remaining)/maximum);
        c.box(x+3,y+h-4,w-6,3,ink);
        c.box(x+3,y+h-4,length,2,remaining>maximum/2?lime:remaining>maximum/5?gold:0xf56b60);
    }
    if(item.count>1&&h>=16){
        auto count=std::to_string(item.count);
        int px=x+w-int(count.size())*6-2,py=y+h-9;
        c.text(px+1,py+1,count,0x151515);c.text(px,py,count,white);
    }
}
}
std::string recipe_guide_name(const ItemStack& item){return item_name(item);}
size_t creative_catalog_count(){return sizeof(vanilla_item_names)/sizeof(vanilla_item_names[0]);}
void draw_creative_catalog(uint16_t* lower,const Gameplay& game,const CreativeCatalogUi& ui,const ControlLayout& layout,UiItemIcon icon,void* context){
    if(!lower)return;
    if(ui.search.state()==KeyboardState::editing){draw_touch_keyboard(lower,ui.search,layout);return;}
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("CREATIVE ITEMS","KREATIV ITEMS"),white,2);
    c.text(8,21,layout.tr("Available under server creative mode","Nur im Kreativmodus des Servers"),muted);
    auto label=[&](const ItemStack& item){return item.count?item_name(item):std::string(layout.tr("Empty slot","Leerer Platz"));};
    if(ui.confirm){
        c.center(160,43,layout.tr("Confirm hotbar slot ","Schnellleiste bestätigen ")+std::to_string(ui.target+1),white);
        c.box(44,63,40,40,tile);draw_stack(c,ui.before,true,45,64,38,38,icon,context);
        c.box(235,63,40,40,tile);draw_stack(c,ui.desired,true,236,64,38,38,icon,context);
        c.text(153,81,">",lime,2);
        c.center(64,112,cut(label(ui.before),21),muted);
        c.center(255,112,cut(label(ui.desired),21),white);
        c.center(160,139,ui.before.count?layout.tr("Replace current item in selected slot?","Aktuelles Item im Platz ersetzen?"):layout.tr("Send selected item to this slot?","Ausgewähltes Item in Platz senden?"),gold);
        c.center(160,157,ui.before_projected?layout.tr("Projected slot; server can correct it.","Vermuteter Platz; Server kann korrigieren."):layout.tr("Server must accept the request.","Server muss Anfrage annehmen."),ui.before_projected?gold:muted);
        c.button(0,192,158,46,layout.tr("B Cancel","B Abbruch"));
        c.button(162,192,158,46,layout.tr("A Send request","A Anfrage senden"),false,true);return;
    }
    for(size_t row=ui.base();row<std::min(ui.rows.size(),ui.base()+CreativeCatalogUi::page_size);++row){
        const auto item=ui.rows[row];const int y=32+25*int(row-ui.base());
        c.box(2,y,156,24,row==ui.selected?green:tile);
        if(item&&icon)icon(context,item,8,y+4,lower);
        c.text(30,y+4,cut(item?item_name({item,1,true}):layout.tr("Clear slot","Platz leeren"),19),white);
        c.text(30,y+14,item?std::to_string(game.creative_item_limit(item))+layout.tr(" max"," max"):layout.tr("Remove item","Item entfernen"),muted);
    }
    c.text(6,162,std::to_string(ui.rows.empty()?0:ui.selected+1)+"/"+std::to_string(ui.rows.size()),lime);
    if(!ui.filter.empty())c.text(6,174,cut(ui.filter,23),muted);
    if(ui.selected<ui.rows.size()){
        const auto item=ui.rows[ui.selected];const auto n=item?(ui.full_stack?game.creative_item_limit(item):1):0;
        c.box(218,42,38,38,tile);if(item)draw_stack(c,{item,int32_t(n),true},true,219,43,36,36,icon,context);
        c.center(240,88,cut(item?item_name({item,int32_t(n),true}):layout.tr("Clear selected slot","Platz leeren"),23));
    }else c.center(240,65,layout.tr("No matching items","Keine passenden Items"),muted);
    c.button(164,100,54,30,"L <");c.button(262,100,58,30,"R >");
    c.center(240,111,layout.tr("Slot ","Platz ")+std::to_string(ui.target+1));
    c.button(164,133,156,27,ui.full_stack?layout.tr("X Full stack","X Stack"):layout.tr("X One item","X Ein Item"));
    c.center(240,166,cut(ui.note,23),gold);
    c.button(0,184,100,24,layout.tr("< Previous","< Zurück"));
    c.button(104,184,100,24,layout.tr("Next >","Weiter >"));
    c.button(208,184,112,24,layout.tr("Y Search","Y Suche"));
    c.button(0,210,144,30,layout.tr("B Return","B Zurück"));
    c.button(148,210,172,30,layout.tr("A Review slot","A Platz prüfen"),false,!ui.rows.empty());
}

void draw_recipe_book(uint16_t* lower,const Gameplay& game,const RecipeBookUi& book,const ControlLayout& layout,UiItemIcon icon,void* context){
    if(!lower)return;
    if(book.search.state()==KeyboardState::editing){draw_touch_keyboard(lower,book.search,layout);return;}
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("RECIPE BOOK","REZEPTBUCH"),white,2);
    c.text(8,21,book.note.empty()?layout.tr("Unlocked recipes from server","Freigeschaltete Server-Rezepte"):cut(book.note,49),book.note.empty()?muted:gold);
    const auto* entry=book.current(game);
    if(book.ghost_view){
        c.box(0,0,320,30,ink);
        c.text(8,5,layout.tr("SERVER RECIPE PREVIEW","SERVER-REZEPTVORSCHAU"),white,2);
        c.text(8,21,layout.tr("The server returned a preview, not a result.","Server meldet Vorschau, kein Ergebnis."),muted);
        if(entry){
            for(size_t i=0;i<entry->ingredients.size();++i){
                const auto& ingredient=entry->ingredients[i];const auto r=book.ghost_ingredient_rect(*entry,i);if(r.w<=0)continue;
                c.box(r.x,r.y,r.w,r.h,tile);uint32_t item=book.ingredient_item(ingredient,i);
                if(item)draw_stack(c,{item,std::max<int32_t>(1,ingredient.icon.count),ingredient.icon.complete},true,r.x,r.y,r.w,r.h,icon,context);
                if(ingredient.alternatives.size()>1)c.text(r.x+1,r.y+23,"+",gold);
            }
            c.text(184,88,">",white,2);c.box(214,74,40,40,tile);
            const auto& result=entry->result.icon;
            if(result.item)draw_stack(c,{result.item,result.count,result.complete},true,215,75,38,38,icon,context);
            c.center(234,123,cut(result.item?item_name({result.item,result.count,result.complete}):layout.tr("Preview","Vorschau"),25),muted);
        }
        c.center(160,166,layout.tr("Check required materials and available slots.","Zutaten und freie Plätze prüfen."),gold);
        c.center(160,182,layout.tr("Nothing was granted by the client.","Der Client hat nichts erzeugt."),muted);
        c.button(0,208,154,32,layout.tr("B Return","B Zurück"));
        c.button(160,208,160,32,layout.tr("X Recipes","X Rezepte"),false,true);return;
    }
    if(game.ghost_recipe()&&!book.confirm)c.button(228,3,88,24,layout.tr("L Preview","L Vorschau"));
    if(book.confirm){
        c.center(160,47,book.maximum?layout.tr("Fill as many as possible?","So viele wie möglich füllen?"):layout.tr("Place recipe ingredients?","Rezept-Zutaten einlegen?"),white);
        if(entry){
            const auto& item=entry->result.icon;
            if(item.item){draw_stack(c,{item.item,item.count,item.complete},true,144,63,32,32,icon,context);c.center(160,104,cut(item_name({item.item,item.count,item.complete}),48));}
        }
        c.center(160,126,layout.tr("The server may rearrange ingredients.","Der Server kann Zutaten umsortieren."),muted);
        c.center(160,140,layout.tr("No result is granted automatically.","Kein Ergebnis wird automatisch gegeben."),muted);
        c.center(160,158,layout.tr("Check the inventory after submission.","Danach das Inventar prüfen."),lime);
        c.button(0,208,156,32,layout.tr("B Cancel","B Abbrechen"));
        c.button(160,208,160,32,layout.tr("A Send request","A Anfrage senden"),false,book.can_fill(game));return;
    }
    for(size_t row=book.base();row<std::min(book.rows.size(),book.base()+RecipeBookUi::page_size);++row){
        const auto* item=game.server_recipe_by_id(book.rows[row]);if(!item)continue;
        const auto& result=item->result.icon;const int y=32+25*int(row-book.base());
        c.box(2,y,151,24,row==book.selected?green:tile);
        if(icon&&result.item)icon(context,result.item,8,y+4,lower);
        c.text(30,y+4,cut(result.item?item_name({result.item,result.count,result.complete}):layout.tr("Special recipe","Spezialrezept"),19),white);
        c.text(30,y+14,item->result.approximate?"Preview":result.item?std::to_string(result.count)+"x":"",muted);
        if(book.highlighted(*item))c.text(103,y+14,layout.tr("NEW","NEU"),gold);
    }
    c.text(8,163,std::to_string(book.rows.empty()?0:book.selected+1)+"/"+std::to_string(book.rows.size()),lime);
    if(!book.filter.empty())c.text(8,174,cut(book.filter,23),muted);
    if(entry){
        c.text(165,35,entry->type==1?layout.tr("Shaped","Geformt"):entry->type==2?layout.tr("Cooking","Schmelzen"):layout.tr("Shapeless","Formlos"),lime);
        bool unresolved=false;
        for(size_t i=0;i<entry->ingredients.size();++i){
            const auto& slot=entry->ingredients[i];const auto r=book.ingredient_rect(*entry,i);if(r.w<=0)continue;
            c.box(r.x,r.y,r.w,r.h,tile);uint32_t item=book.ingredient_item(slot,i);
            if(item)draw_stack(c,{item,std::max<int32_t>(1,slot.icon.count),slot.icon.complete},true,r.x,r.y,r.w,r.h,icon,context);
            if(slot.alternatives.size()>1)c.text(r.x+1,r.y+17,"+",gold);
            if(slot.approximate||!slot.tags.empty())unresolved=true;
        }
        c.text(244,75,">",white,2);c.box(268,65,35,32,tile);
        const auto& result=entry->result.icon;
        if(result.item)draw_stack(c,{result.item,result.count,result.complete},true,269,65,32,31,icon,context);
        c.center(239,131,cut(result.item?item_name({result.item,result.count,result.complete}):layout.tr("Server preview","Server-Vorschau"),24));
        if(entry->result.approximate||unresolved)c.center(239,141,layout.tr("Variant / tag preview","Varianten / Tag"),muted);
        c.button(158,151,78,30,layout.tr("A Fill 1","A Einmal"),false,book.can_fill(game));
        c.button(239,151,81,30,layout.tr("R Fill max","R Max."),false,book.can_fill(game));
    }else c.center(236,90,layout.tr("No matching recipe","Kein passendes Rezept"),muted);
    c.button(0,184,100,25,layout.tr("< Previous","< Zurück"));
    c.button(104,184,100,25,layout.tr("Next >","Weiter >"));
    c.button(208,184,112,25,layout.tr("Y Search","Y Suche"));
    c.button(0,211,154,29,layout.tr("B Return","B Zurück"));
    if(book.allows_manual(game))c.button(162,211,158,29,layout.tr("X Manual guide","X Anleitung"));
}
void draw_recipe_guide(uint16_t* lower,const Gameplay& game,const RecipeGuideUi& guide,const ControlLayout& layout,UiItemIcon icon,void* context){
    if(!lower)return;
    if(guide.search.state()==KeyboardState::editing){draw_touch_keyboard(lower,guide.search,layout);return;}
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    c.text(8,5,layout.tr("RECIPE GUIDE","REZEPTBUCH"),white,2);
    c.text(8,21,layout.tr("Local reference - craft manually","Lokale Anleitung - selbst herstellen"),muted);
    for(size_t row=guide.base();row<std::min(guide.rows.size(),guide.base()+RecipeGuideUi::page_size);++row){
        RecipeGuideEntry entry;if(!game.recipe_guide(guide.rows[row],guide.table,entry))continue;
        int y=32+25*int(row-guide.base());c.box(2,y,151,24,row==guide.selected?green:tile);
        if(icon)icon(context,entry.result.item,8,y+4,lower);
        c.text(30,y+4,cut(item_name(entry.result),19),white);
        c.text(30,y+14,std::to_string(entry.result.count)+"x",muted);
    }
    const auto count=guide.rows.size();
    c.text(8,163,std::to_string(count?guide.selected+1:0)+"/"+std::to_string(count),lime);
    if(!guide.filter.empty())c.text(8,174,cut(guide.filter,23),muted);
    RecipeGuideEntry current;
    if(guide.current(game,current)){
        c.text(165,35,current.width?layout.tr("Shaped","Geformt"):layout.tr("Shapeless","Formlos"),lime);
        const size_t side=guide.table?3:2;
        const int base_x=guide.table?168:181;
        for(size_t y=0;y<side;++y)for(size_t x=0;x<side;++x)c.box(base_x+int(x)*26,50+int(y)*26,25,25,tile);
        for(size_t i=0;i<current.ingredients.size();++i){
            auto r=guide.ingredient_rect(current,i);if(r.w<=0)continue;
            ItemStack ingredient{guide.ingredient_item(game,current,i),1,true};
            c.box(r.x,r.y,r.w,r.h,0x596068);
            draw_stack(c,ingredient,true,r.x,r.y,r.w,r.h,icon,context);
            if(current.ingredients[i].alternatives>1)c.text(r.x+1,r.y+17,"+",gold);
        }
        c.text(252,76,">",white,2);c.box(272,66,34,32,tile);
        draw_stack(c,current.result,true,273,66,32,31,icon,context);
        c.center(240,139,cut(item_name(current.result)+" x"+std::to_string(current.result.count),24),white);
        c.center(240,155,layout.tr("Tap + to cycle variants","Tippe + für Varianten"),muted);
    }else c.center(236,90,layout.tr("No matching recipe","Kein passendes Rezept"),muted);
    c.button(0,184,100,25,layout.tr("< Previous","< Zurück"));
    c.button(104,184,100,25,layout.tr("Next >","Weiter >"));
    c.button(208,184,112,25,layout.tr("Y Search","Y Suche"));
    if(game.server_recipe_count()){
        c.button(0,211,154,29,layout.tr("B Return","B Zurück"));
        c.button(162,211,158,29,layout.tr("X Server recipes","X Server-Rezepte"));
    }else c.button(0,211,320,29,layout.tr("B Return to inventory","B Zurück zum Inventar"),false,true);
}
void draw_book_editor(uint16_t* lower,const BookEditorUi& editor,const ControlLayout& layout){
    if(!lower||!editor.visible)return;
    if(editor.keyboard.state()==KeyboardState::editing){draw_touch_keyboard(lower,editor.keyboard,layout);return;}
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,5,layout.tr("WRITABLE BOOK","BESCHREIBBARES BUCH"),white,2);
    c.text(8,21,editor.note.empty()?layout.tr("Local draft; nothing sent yet.","Lokaler Entwurf; nichts gesendet."):cut(editor.note,35),editor.note.empty()?muted:gold);
    c.text(236,21,std::to_string(editor.pages.empty()?0:editor.page+1)+"/"+std::to_string(editor.pages.size()),lime);
    if(editor.confirm){
        c.center(160,58,editor.signing?layout.tr("Sign this book permanently?","Buch dauerhaft signieren?"):layout.tr("Save the writable book?","Beschreibbares Buch speichern?"),white);
        if(editor.signing)c.center(160,80,cut(editor.title,47),gold);
        size_t bytes=0;for(const auto& page:editor.pages)bytes+=page.size();
        c.center(160,103,std::to_string(editor.pages.size())+layout.tr(" pages / "," Seiten / ")+std::to_string(bytes)+layout.tr(" bytes"," Bytes"),muted);
        c.center(160,127,editor.signing?layout.tr("Signing makes the book read-only.","Signieren macht das Buch schreibgeschützt."):layout.tr("The server may accept or correct it.","Der Server kann annehmen oder korrigieren."),gold);
        if(editor.signing)c.center(160,143,layout.tr("The server assigns the author.","Der Server setzt den Autor."),muted);
        c.button(0,208,154,32,layout.tr("B Back","B Zurück"));
        c.button(158,208,162,32,editor.signing?layout.tr("A Sign book","A Buch signieren"):layout.tr("A Save book","A Buch speichern"),false,true);return;
    }
    c.box(8,36,304,119,0xe5d6b3);
    for(size_t i=editor.scroll;i<std::min(editor.lines.size(),editor.scroll+BookEditorUi::visible_lines);++i)
        c.text(14,37+int(i-editor.scroll)*8,editor.lines[i],0x30251d);
    c.button(0,156,79,24,layout.tr("Text up","Text hoch"),false,editor.scroll>0);
    c.button(80,156,79,24,layout.tr("Text down","Text runter"),false,editor.scroll+BookEditorUi::visible_lines<editor.lines.size());
    c.button(160,156,160,24,layout.tr("X Edit page","X Seite ändern"));
    c.button(0,182,79,24,layout.tr("< Page","< Seite"),false,editor.page>0);
    c.button(80,182,79,24,layout.tr("Page >","Seite >"),false,editor.page+1<editor.pages.size());
    c.button(160,182,79,24,layout.tr("L Add","L Hinzufügen"),false,editor.pages.size()<100);
    c.button(240,182,80,24,layout.tr("R Remove","R Entfernen"),false,!editor.pages.empty());
    c.button(0,208,106,32,layout.tr("B Cancel","B Abbrechen"));
    c.button(106,208,107,32,layout.tr("A Review save","A Prüfen"),false,editor.can_save());
    c.button(213,208,107,32,layout.tr("Y Sign","Y Signieren"),false,editor.can_sign());
}
void draw_map_preview(uint16_t* lower,const MapPreviewUi& viewer,const MapImage779* image,const ControlLayout& layout){
    if(!lower||!viewer.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,5,layout.tr("MAP #","KARTE #")+std::to_string(viewer.id),white,2);
    c.text(8,21,layout.tr("Observed server map data","Serverseitig empfangene Kartendaten"),muted);
    if(viewer.visual&&image){
        c.box(94,34,132,132,0x714e2f);
        std::unique_ptr<MapPresentedPixels> composed;
        if(ui_map_art&&ui_map_art->count()){
            composed.reset(new(std::nothrow) MapPresentedPixels);
            if(composed){std::vector<MapVisualMarker> marks;marks.reserve(std::min<size_t>(128,image->decorations.size()));
                if(image->decorations_known)for(size_t i=0;i<image->decorations.size()&&i<128;++i){const auto& m=image->decorations[i];marks.push_back({m.type,m.x,m.y,m.rotation});}
                compose_map_presentation779(*viewer.visual,marks,*composed,map_art_background,map_art_decoration,ui_map_art);
                blit_ui_sprite565(composed->rgba.data(),composed->rgba.size(),128,128,lower,320*240,96,36,128,128);
            }
        }
        if(!composed){
            for(int y=0;y<128;y+=4)for(int x=0;x<128;x+=4)c.box(96+x,36+y,4,4,((x/4+y/4)&1)?0x55595f:0x363a40);
            for(size_t n=0;n<map_visual_pixels;++n)if(viewer.visual->known.test(n)&&viewer.visual->rgba[n*4+3]==0){
                std::array<uint8_t,4> sample{};if(map_color779(image->colors[n],sample))c.box(96+int(n%128),36+int(n/128),1,1,0xe5d6b3);
            }
            blit_ui_sprite565(viewer.visual->rgba.data(),viewer.visual->rgba.size(),128,128,lower,320*240,96,36,128,128);
        }
        if(image->decorations_known)for(size_t i=0;i<image->decorations.size();++i){const auto& marker=image->decorations[i];float px=0,py=0;
            if(!map_marker_position779(marker.x,marker.y,marker.rotation,px,py))continue;
            const int mx=96+std::clamp(int(px),0,127),my=36+std::clamp(int(py),0,127);const bool selected=i==viewer.selected_marker;
            if(!composed||i>=128||!ui_map_art->decoration_type_id(marker.type)){
                c.box(mx,my,2,2,ink);c.box(mx,my,1,1,selected?gold:white);
            }else if(selected){
                // Indicate selected actual sprite without hiding its artwork.
                const int left=std::max(96,mx-6),right=std::min(223,mx+6),top=std::max(36,my-6),bottom=std::min(163,my+6);
                c.box(left,top,right-left+1,1,gold);c.box(left,bottom,right-left+1,1,gold);c.box(left,top,1,bottom-top+1,gold);c.box(right,top,1,bottom-top+1,gold);
            }
        }
        c.text(8,45,layout.tr("Received","Empfangen"),muted);
        c.text(8,57,std::to_string(viewer.visual->known.count())+"/16384",lime);
        c.text(8,76,layout.tr("Scale ","Zoom ")+std::to_string(image->scale),muted);
        c.text(8,90,image->locked?layout.tr("Locked","Gesperrt"):layout.tr("Live","Live"),muted);
        if(viewer.visual->invalid)c.text(8,107,std::to_string(viewer.visual->invalid)+layout.tr(" invalid"," ungültig"),gold);
        c.text(232,45,layout.tr("Markers","Marker"),muted);
        c.text(232,57,image->decorations_known?std::to_string(image->decorations.size()):"?",lime);
        if(viewer.selected_marker<image->decorations.size()){
            const auto& m=image->decorations[viewer.selected_marker];
            c.text(232,76,"#"+std::to_string(m.type),gold);c.text(232,90,"Rot "+std::to_string(m.rotation),muted);
            if(composed){const auto named=canonical_map_decoration_name_779(m.type);if(!named.empty()&&m.label.empty())c.center(160,170,cut(std::string(named),49),white);}
            if(!m.label.empty())c.center(160,170,cut(ui_safe_line(m.label),49),white);
        }
        c.center(160,181,composed?layout.tr("Pattern = unreceived terrain","Muster = nicht empfangenes Terrain"):layout.tr("Checkerboard = unreceived / invalid","Raster = nicht empfangen / ungültig"),muted);
    }else c.center(160,99,layout.tr("Waiting for observed map pixels","Warte auf empfangene Kartenpixel"),muted);
    c.button(0,196,94,38,layout.tr("< Marker","< Marker"),false,image&&viewer.selected_marker>0);
    c.button(96,196,94,38,layout.tr("Marker >","Marker >"),false,image&&viewer.selected_marker+1<image->decorations.size());
    c.button(192,196,128,38,layout.tr("B Close map","B Karte schließen"),false,true);
}
void draw_hand_book_reader(uint16_t* lower,const HandBookReaderUi& reader,const ControlLayout& layout){
    if(!lower||!reader.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    const auto* book=reader.book.get();
    c.text(8,5,book&&!book->title.empty()?cut(ui_safe_line(book->title),43):layout.tr("WRITTEN BOOK","GESCHRIEBENES BUCH"),white);
    if(book&&!book->author.empty())c.text(8,17,cut(layout.tr("By ","Von ")+ui_safe_line(book->author),38),muted);
    if(book&&!book->pages.empty())c.text(236,17,std::to_string(reader.page+1)+"/"+std::to_string(book->pages.size()),lime);
    c.box(8,36,304,137,0xe5d6b3);
    if(!book)c.center(160,86,layout.tr("Book content unavailable","Buchinhalt nicht verfügbar"),0x4a3626);
    else for(size_t i=reader.scroll;i<std::min(reader.lines.size(),reader.scroll+HandBookReaderUi::visible_lines);++i)
        c.text(14,40+int(i-reader.scroll)*8,reader.lines[i],0x30251d);
    if(book&&book->truncated)c.center(160,166,layout.tr("Some text was omitted for size","Text teilweise gekürzt"),0x7d3420);
    c.button(0,174,79,25,layout.tr("L Text up","L Hoch"),false,reader.scroll>0);
    c.button(80,174,79,25,layout.tr("R Text down","R Runter"),false,reader.scroll+HandBookReaderUi::visible_lines<reader.lines.size());
    c.button(160,174,79,25,layout.tr("< Page","< Seite"),false,reader.page>0);
    c.button(240,174,80,25,layout.tr("Page >","Seite >"),false,book&&reader.page+1<book->pages.size());
    c.button(0,204,320,36,layout.tr("B Close book","B Buch schliessen"),false,true);
}
void draw_lectern_reader(uint16_t* lower,const Gameplay& game,const LecternReaderUi& reader,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    const auto* book=game.lectern_book();
    const auto title=book&&!book->title.empty()?cut(ui_safe_line(book->title),43):layout.tr("LECTERN","LESEPULT");
    c.text(8,5,title,white);
    if(book&&!book->author.empty())c.text(8,17,cut(layout.tr("By ","Von ")+ui_safe_line(book->author),38),muted);
    if(book&&reader.page>=0)c.text(236,17,std::to_string(reader.page+1)+"/"+std::to_string(book->pages.size()),lime);
    if(reader.confirm){
        c.center(160,70,layout.tr("Take the book from this lectern?","Buch vom Lesepult nehmen?"),white);
        c.center(160,112,layout.tr("Requires inventory space and server approval.","Benötigt Platz und Server-Bestätigung."),muted);
        c.button(0,204,154,36,layout.tr("B Cancel","B Abbrechen"));
        c.button(158,204,162,36,layout.tr("A Take book","A Buch nehmen"),false,reader.can_take(game));return;
    }
    c.box(8,36,304,137,0xe5d6b3);
    if(!book||reader.page<0)c.center(160,86,layout.tr("Waiting for server book data","Warte auf Server-Buchdaten"),0x4a3626);
    else for(size_t i=reader.scroll;i<std::min(reader.lines.size(),reader.scroll+LecternReaderUi::visible_lines);++i)
        c.text(14,40+int(i-reader.scroll)*8,reader.lines[i],0x30251d);
    c.button(0,174,79,25,layout.tr("L Text up","L Hoch"),false,reader.scroll>0);
    c.button(80,174,79,25,layout.tr("R Text down","R Runter"),false,reader.scroll+LecternReaderUi::visible_lines<reader.lines.size());
    c.button(160,174,79,25,layout.tr("< Page","< Seite"),false,reader.can_page(game,-1));
    c.button(240,174,80,25,layout.tr("Page >","Seite >"),false,reader.can_page(game,1));
    const auto note=game.lectern_page_pending()?layout.tr("Waiting for page","Warte auf Seite"):game.lectern_take_pending()?layout.tr("Waiting for take","Warte auf Entnahme"):book&&book->truncated?layout.tr("Some text was omitted for size","Text teilweise gekürzt"):cut(reader.note,49);
    if(!note.empty())c.center(160,166,cut(note,49),0x7d3420);
    c.button(0,204,154,36,layout.tr("B Close","B Schliessen"));c.button(158,204,162,36,layout.tr("A Take book","A Buch nehmen"),false,reader.can_take(game));
}
void draw_workstation_choice(uint16_t* lower,const Gameplay& game,const WorkstationChoiceUi& ui,const ControlLayout& layout,UiItemIcon icon,void* context){
    if(!lower)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,30,ink);
    if(ui.kind==WorkstationChoiceKind::beacon){
        c.text(8,5,layout.tr("BEACON EFFECTS","LEUCHTFEUER"),white,2);
        c.text(8,21,ui.beacon_known?layout.tr("Server tier ","Server-Stufe ")+std::to_string(ui.beacon_level):layout.tr("Waiting for server properties","Warte auf Serverdaten"),muted);
        for(unsigned i=0;i<beacon_choices.size();++i){
            const auto& choice=beacon_choices[i];const int x=i%2?164:10,y=40+30*int(i/2);
            c.button(x,y,146,28,layout.tr(choice.label,choice.german),choice.id==ui.beacon_primary,ui.beacon_known&&ui.beacon_level>=choice.tier);
        }
        c.text(10,131,layout.tr("Secondary effect (tier 4)","Sekundäre Wirkung (Stufe 4)"),muted);
        c.button(0,140,106,32,layout.tr("None","Keine"),ui.beacon_secondary<0);
        c.button(107,140,106,32,layout.tr("Primary II","Primär II"),ui.beacon_secondary>=0&&ui.beacon_secondary==ui.beacon_primary,ui.beacon_level==4&&ui.beacon_primary>=0);
        c.button(214,140,106,32,layout.tr("Regeneration","Regeneration"),ui.beacon_secondary==9,ui.beacon_level==4&&ui.beacon_primary>=0);
        c.center(160,183,layout.tr("Insert payment in the beacon inventory.","Zahlungsmittel ins Leuchtfeuer legen."),muted);
        c.center(160,195,cut(ui.note,49),gold);
        c.button(0,208,150,32,layout.tr("B Return","B Zurück"));
        c.button(154,208,166,32,layout.tr("A Confirm effect","A Wirkung bestätigen"),false,ui.beacon_can_submit(game));
    }else if(ui.kind==WorkstationChoiceKind::loom){
        c.text(8,5,layout.tr("LOOM PATTERNS","WEBSTUHL MUSTER"),white,2);
        c.text(8,21,layout.tr("Server-provided patterns","Serverseitige Muster"),muted);
        for(size_t row=ui.loom_base();row<std::min(ui.loom_rows.size(),ui.loom_base()+WorkstationChoiceUi::loom_page_size);++row){
            const auto id=ui.loom_rows[row];std::string name;
            if(!game.loom_pattern_name(id,name))name=layout.tr("Pattern #","Muster #")+std::to_string(id);
            else{auto colon=name.find(':');if(colon!=name.npos)name.erase(0,colon+1);std::replace(name.begin(),name.end(),'_',' ');}
            const int y=32+24*int(row-ui.loom_base());c.box(10,y,300,23,row==ui.loom_selected?green:tile);
            c.text(18,y+7,cut(name,44),white);
        }
        if(ui.loom_rows.empty())c.center(160,94,layout.tr("Insert banner and dye; wait for server.","Banner und Farbe einlegen; Server abwarten."),muted);
        c.button(10,178,146,24,layout.tr("< Previous","< Zurück"));
        c.button(164,178,146,24,layout.tr("Next >","Weiter >"));
        c.button(0,208,150,32,layout.tr("B Return","B Zurück"));
        c.button(154,208,166,32,layout.tr("A Select pattern","A Muster wählen"),false,!ui.loom_rows.empty()&&game.cursor().count==0);
        if(!ui.note.empty())c.center(160,204,cut(ui.note,49),gold);
    }else if(ui.kind==WorkstationChoiceKind::stonecut){
        c.text(8,5,layout.tr("STONECUTTER","STEINSÄGE"),white,2);
        c.text(8,21,layout.tr("Server recipes • ","Server-Rezepte • ")+std::to_string(ui.stonecut_rows.size()),muted);
        for(size_t row=ui.stonecut_base();row<std::min(ui.stonecut_rows.size(),ui.stonecut_base()+WorkstationChoiceUi::stonecut_page_size);++row){
            const auto& item=ui.stonecut_rows[row];const int n=int(row-ui.stonecut_base()),x=(n%2)*160+2,y=32+(n/2)*29;
            c.box(x,y,156,28,row==ui.stonecut_selected?green:tile);
            if(icon)icon(context,item.item,x+5,y+5,lower);
            c.text(x+26,y+4,cut(item_name(item),19),white);
            c.text(x+26,y+16,std::to_string(item.count)+"x",muted);
        }
        if(ui.stonecut_rows.empty())c.center(160,94,layout.tr("Insert material to see recipes.","Material einlegen, um Rezepte zu sehen."),muted);
        c.button(10,178,146,24,layout.tr("< Previous","< Zurück"));
        c.button(164,178,146,24,layout.tr("Next >","Weiter >"));
        c.button(0,208,150,32,layout.tr("B Return","B Zurück"));
        c.button(154,208,166,32,layout.tr("A Choose recipe","A Rezept wählen"),false,!ui.stonecut_rows.empty()&&game.cursor().count==0);
        if(!ui.note.empty())c.center(160,204,cut(ui.note,49),gold);
    }
}
void draw_native_module_preferences(uint16_t* lower,const NativeModulePreferencePanel& panel,const ControlLayout& layout){
    if(!lower||!panel.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    c.text(8,4,layout.tr("MODULE PREFERENCES","MODUL-EINSTELLUNGEN"),white);c.text(8,19,cut(panel.notice.empty()?layout.tr("Applied at next compatible activation","Bei nächster kompatibler Aktivierung"):panel.notice,48),muted);
    auto rows=panel.rows();const size_t selected=rows.empty()?0:std::min(panel.selected,rows.size()-1),base=selected/NativeModulePreferencePanel::page_size*NativeModulePreferencePanel::page_size;
    for(size_t i=base;i<std::min(rows.size(),base+NativeModulePreferencePanel::page_size);++i){const auto& row=rows[i];const int y=34+29*int(i-base);
        c.box(10,y,300,28,i==selected?0x304736:tile);c.text(18,y+3,cut(row.label,32),row.editable?white:muted);
        const auto value=row.invalid?layout.tr("Needs review","Prüfen"):row.display=="On"?layout.tr("On","An"):row.display=="Off"?layout.tr("Off","Aus"):row.display;
        c.text(18,y+15,cut(row.module+" • "+value,32),row.invalid?gold:lime);
        if(row.editable){c.button(232,y,39,28,"<");c.button(272,y,39,28,">");}
    }
    if(rows.empty())c.center(160,94,layout.tr("No compiled module preferences","Keine nativen Modul-Einstellungen"),muted);
    c.button(10,183,146,23,layout.tr("Earlier","Zurück"),false,base>0);c.button(164,183,146,23,layout.tr("More","Weiter"),false,base+5<rows.size());
    c.button(0,208,104,32,layout.tr("B Back","B Zurück"));c.button(106,208,106,32,layout.tr("X Reset","X Standard"),false,!rows.empty()&&rows[selected].overridden);c.button(214,208,106,32,layout.tr("Y Save","Y Speichern"),false,panel.changed());
}
bool draw_native_status_overlay(uint16_t* lower,const NativeStatusOverlay& view,const NativeModuleRegistry& runtime,uint64_t conn,uint64_t world,const ControlLayout& layout){
    if(!lower||!native_status_overlay_current(view,runtime,conn,world))return false;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,35,ink);
    c.text(8,5,cut(view.spec.title,48),white);c.text(8,21,cut(view.snapshot.target,48),muted);
    for(size_t i=0;i<view.snapshot.values.size();++i){const auto& value=view.snapshot.values[i];const int y=42+39*int(i);
        c.box(10,y,300,37,tile);c.text(18,y+4,cut(view.spec.rows[i].label,46),white);
        const bool observed=value.state==NativeOverlayState::confirmed;
        c.text(18,y+17,observed?cut(value.value,46):value.state==NativeOverlayState::pending?layout.tr("Waiting for server","Server wird abgewartet"):layout.tr("Not observed","Nicht beobachtet"),observed?lime:gold);
    }
    c.button(0,208,320,32,layout.tr("B Back","B Zurück"));return true;
}
void draw_native_module_actions(uint16_t* lower,const NativeModuleActionPanel& panel,const NativeUiRegistry& registry,const ControlLayout& layout){
    if(!lower||!panel.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    const auto* entry=panel.entry(registry);
    if(!entry){c.text(8,5,layout.tr("MODULE UNAVAILABLE","MODUL NICHT VERFÜGBAR"),gold);c.button(0,208,154,32,layout.tr("B Return","B Zurück"));return;}
    c.text(8,5,cut(entry->module.label,48),white,1);
    c.text(8,21,cut(panel.note.empty()?layout.tr("Actual native actions","Echte native Aktionen"):panel.note,48),panel.note.empty()?muted:gold);
    const bool ready=panel.allowed(registry,panel.selected);
    const auto* action=panel.selected<entry->module.actions.size()?&entry->module.actions[panel.selected]:nullptr;
    const bool choices=panel.choosing&&action&&action->kind==NativeUiActionKind::choice;
    const size_t count=choices?action->choices.size():panel.observed.size(),position=choices?panel.choice:panel.selected,base=position/5*5;
    for(size_t i=base;i<std::min(count,base+5);++i){
        const int y=34+30*int(i-base);const bool selected=i==position;const bool enabled=choices?ready:panel.allowed(registry,i);
        c.box(10,y,300,29,selected?0x304736:tile);
        if(choices){c.text(18,y+5,cut(action->choices[i],44),enabled?white:muted);if(panel.observed[panel.selected].known&&panel.observed[panel.selected].selected_choice==i)c.text(282,y+5,"*",lime);}
        else{const auto& descriptor=entry->module.actions[i];const auto& observed=panel.observed[i];c.text(18,y+4,cut(descriptor.label,44),enabled?white:muted);
            std::string detail=observed.detail;if(detail.empty())detail=enabled?descriptor.description:layout.tr("Unavailable","Nicht verfügbar");
            c.text(18,y+16,cut(detail,44),enabled?muted:gold);
            if(observed.known&&descriptor.kind==NativeUiActionKind::toggle)c.text(277,y+4,observed.toggled?"ON":"OFF",lime);
            else if(observed.known&&descriptor.kind==NativeUiActionKind::choice&&observed.selected_choice<descriptor.choices.size())c.text(240,y+4,cut(descriptor.choices[observed.selected_choice],11),lime);
        }
    }
    if(!count)c.center(160,93,layout.tr("No available actions","Keine verfügbaren Aktionen"),muted);
    c.button(10,184,146,22,layout.tr("< Earlier","< Zurück"),false,base>0);c.button(164,184,146,22,layout.tr("More >","Weiter >"),false,base+5<count);
    c.button(0,208,154,32,layout.tr("B Back","B Zurück"));
    const auto label=choices?layout.tr("A Apply choice","A Auswahl anwenden"):action&&action->kind==NativeUiActionKind::hold?layout.tr("Hold action","Aktion halten"):action&&action->kind==NativeUiActionKind::choice?layout.tr("A Choose","A Auswählen"):layout.tr("A Request","A Anfordern");
    c.button(158,208,162,32,label,panel.holding,ready);
}
void draw_native_menu_screen(uint16_t* lower,const NativeMenuUi& ui,const NativeMenuPresentation& presentation,const NativeMenuFocus& focus,const ControlLayout& layout,UiItemIcon icon,void* context,UiStackIcon stack_icon,UiNativeItemName native_name){
    if(!lower||!ui.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,0x263039);c.box(0,0,320,23,ink);
    const auto& schema=ui.schema;const auto& observed=presentation.state;
    c.text(8,4,cut(schema.title.empty()?layout.tr("NATIVE MENU","NATIVES MENÜ"):schema.title,48),white);
    if(!presentation.valid()||!ui.valid(observed)){
        c.center(160,94,layout.tr("Menu changed; return and reopen.","Menü geändert; erneut öffnen."),gold);
        c.button(0,208,120,32,layout.tr("B Return","B Zurück"));return;
    }
    if(!presentation.status_lines.empty()){
        const auto n=std::min(focus.status_index,presentation.status_lines.size()-1);
        c.text(8,14,cut(presentation.status_lines[n],42),lime);
        c.text(270,14,std::to_string(n+1)+"/"+std::to_string(presentation.status_lines.size()),muted);
    }else c.text(8,14,cut(schema.module,42),muted);
    const bool actions_enabled=!presentation.pending&&!presentation.timed_out&&!presentation.close_requested;
    for(size_t n=0;n<schema.slots.size();++n){
        const auto& cell=schema.slots[n];const auto rect=cell.rect;const bool known=observed.known[cell.wire_slot];const bool actionable=actions_enabled&&known&&(observed.action_policy[cell.wire_slot]&cell.allowed);
        const bool selected=focus.kind==NativeMenuFocusKind::slot&&focus.index==n;
        c.box(rect.x,rect.y,rect.w,rect.h,selected?lime:0x151d27);
        c.box(rect.x+2,rect.y+2,rect.w-4,rect.h-4,cell.kind==NativeMenuSlotKind::output?0x4e533b:tile);
        draw_stack(c,presentation.items[cell.wire_slot],known,rect.x+2,rect.y+2,rect.w-4,rect.h-4,icon,context,0,stack_icon);
        if(!actionable)c.box(rect.x+1,rect.y+rect.h-2,rect.w-2,1,muted);
    }
    for(size_t n=0;n<schema.buttons.size();++n){const auto& b=schema.buttons[n];const auto rect=b.rect;const bool selected=focus.kind==NativeMenuFocusKind::button&&focus.index==n;c.button(rect.x,rect.y,rect.w,rect.h,cut(b.label,std::max<size_t>(1,rect.w/6)),selected,actions_enabled&&observed.button_allowed[n]);}
    std::string detail;
    if(focus.kind==NativeMenuFocusKind::slot&&focus.index<schema.slots.size()){
        const auto& slot=schema.slots[focus.index];if(observed.known[slot.wire_slot]){const auto& item=presentation.items[slot.wire_slot];
            if(item.count>0){if(native_name)detail=native_name(context,item.item);if(detail.empty())detail=item_name(item);detail+=" x"+std::to_string(item.count);}
            else detail=layout.tr("Empty slot","Leerer Slot");
            if(!(observed.action_policy[slot.wire_slot]&slot.allowed))detail+=" / "+std::string(layout.tr("Read-only","Nur lesen"));
        }else detail=layout.tr("Awaiting server slot","Warte auf Server-Slot");
    }
    if(presentation.close_requested)detail=layout.tr("Closing requires actual server response","Schließen benötigt Server-Rückmeldung");
    else if(presentation.timed_out)detail=layout.tr("No receipt; wait or reopen","Keine Rückmeldung; warten oder neu öffnen");
    else if(presentation.pending)detail=layout.tr("Waiting for actual server update","Warte auf echte Server-Aktualisierung");
    c.text(8,201,cut(detail,48),actions_enabled?white:gold);
    c.button(0,210,120,30,layout.tr("B Return","B Zurück"),false,!presentation.close_requested);
    c.button(124,210,94,30,layout.tr("L Status <","L Status <"),false,focus.status_index>0);
    c.button(222,210,98,30,layout.tr("R Status >","R Status >"),false,focus.status_index+1<presentation.status_lines.size());
}
void draw_item_details(uint16_t* lower,const ItemDetailsUi& details,const ControlLayout& layout,UiItemIcon icon,void* context,UiStackIcon stack_icon){
    if(!lower||!details.visible)return;
    Canvas c{nullptr,lower};c.box(0,0,320,240,bg);c.box(0,0,320,32,ink);
    draw_stack(c,details.item,true,6,5,24,24,icon,context,details.maximum,details.predicted?nullptr:stack_icon);
    c.text(36,5,layout.tr("ITEM DETAILS","ITEM-DETAILS"),lime);
    c.text(36,17,cut(details.title,44),white);
    for(size_t n=details.scroll;n<std::min(details.lines.size(),details.scroll+ItemDetailsUi::page);++n){const int y=34+int(n-details.scroll)*9;
        if(n%2)c.box(4,y-1,312,9,tile);
        c.text(8,y,details.lines[n],white);
    }
    c.button(0,207,96,33,layout.tr("Earlier","Zurück"),false,details.scroll>0);
    c.button(100,207,96,33,layout.tr("More","Weiter"),false,details.scroll+ItemDetailsUi::page<details.lines.size());
    c.button(200,207,120,33,layout.tr("B Return","B Zurück"),false,true);
}
void draw_inventory_screen(uint16_t* lower,const InventoryView& v,size_t focus,const std::string& title,
    const std::string& detail,UiItemIcon icon,void* context,bool split,bool quick,bool spread,UiStackIcon stack_icon,const ControlLayout& layout){
    if(!lower)return;
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,0x242424);
    c.box(3,2,314,236,0x202020);
    c.box(5,4,310,232,0xc6c6c6);
    c.box(6,5,308,2,0xffffff);c.box(6,5,2,230,0xffffff);
    c.box(312,5,2,230,0x555555);c.box(6,233,308,2,0x555555);
    const bool craft=!v.remote_menu&&v.crafting_preview;
    if(v.station!=Workstation::merchant&&v.station!=Workstation::enchanting){
        c.text(12,8,cut(title,25),0x383838);
        c.button(176,5,72,17,quick?layout.tr("Quick:ON","Schnell:AN"):layout.tr("Quick","Schnell"),quick);
        c.button(252,5,57,17,spread?layout.tr("Spread","Verteilen"):split?layout.tr("One:ON","Einzeln:AN"):layout.tr("One/Drag","Einzeln/Zug"),split||spread);
    }
    if(craft){
        c.text(18,16,layout.tr("Armor","Rüstung"),0x555555);
        c.text(90,40,layout.tr("Offhand","Nebenhand"),0x555555);
        c.text(170,16,layout.tr("Crafting","Herstellen"),0x555555);
        c.text(226,45,">",0x383838);
        c.text(25,82,layout.tr("Inventory","Inventar"),0x383838);
    }
    if(v.chest_rows){
        int y=v.storage_slots==5?84:19+int(v.chest_rows)*18;
        c.box(25,y,269,3,0x555555);
    }
    const bool station=v.station!=Workstation::none;
    if(station){
        c.text(25,82,layout.tr("Inventory","Inventar"),0x383838);
        switch(v.station){
        case Workstation::mount:
            c.text(57,30,layout.tr("Gear 1","Rüst. 1"),0x555555);c.text(57,56,layout.tr("Gear 2","Rüst. 2"),0x555555);
            if(v.mount_columns)c.text(104,16,layout.tr("Storage","Lager"),0x555555);
            else c.text(150,44,layout.tr("No storage","Kein Lager"),0x555555);
            c.text(57,69,layout.tr("View","Nur Info"),0x8c3424);break;
        case Workstation::crafting:c.text(190,48,">",0x383838,2);break;
        case Workstation::furnace:
            c.text(135,25,layout.tr("Input","Eingang"),0x555555);c.text(135,63,layout.tr("Fuel","Brennstoff"),0x555555);c.text(181,45,">",0x383838,2);
            if(v.cook_known){c.box(150,53,49,5,0x555555);c.box(150,53,int(49ll*std::min(v.cook_progress,v.cook_total)/v.cook_total),5,green);}
            if(v.fuel_known){c.box(135,49,31,5,0x555555);c.box(135,49,int(31ll*std::min(v.fuel_progress,v.fuel_total)/v.fuel_total),5,gold);}
            break;
        case Workstation::grindstone:c.text(120,46,"+",0x383838,2);c.text(200,46,">",0x383838,2);break;
        case Workstation::cartography:
            c.text(72,28,layout.tr("Map","Karte"),0x555555);c.text(145,28,layout.tr("Material","Material"),0x555555);c.text(235,28,layout.tr("Result","Ergebnis"),0x555555);
            c.text(120,46,"+",0x383838,2);c.text(200,46,">",0x383838,2);
            c.text(16,69,v.cartography_clone_ready?layout.tr("Server map clone ready","Kopie bereit (Server)"):layout.tr("Scale / lock may be unsupported","Skalieren / Sperren evtl. nicht möglich"),0x383838);break;
        case Workstation::beacon:
            c.text(120,27,layout.tr("Payment","Zahlung"),0x555555);
            c.text(12,43,v.beacon_known?"Tier "+std::to_string(v.beacon_level):"Waiting for tier",0x383838);
            c.button(185,30,125,35,v.beacon_pending?layout.tr("Waiting...","Warte..."):"SELECT Effects",false,!v.beacon_pending);break;
        case Workstation::loom:
            c.text(28,31,layout.tr("Banner","Banner"),0x555555);c.text(106,31,layout.tr("Dye","Farbe"),0x555555);c.text(183,31,layout.tr("Pattern","Muster"),0x555555);c.text(255,31,layout.tr("Result","Ergebnis"),0x555555);
            c.button(10,67,140,21,layout.tr("SELECT Patterns","SELECT Muster"));
            c.text(161,74,std::to_string(v.loom_pattern_count)+" choices",0x383838);break;
        case Workstation::anvil:c.text(120,46,"+",0x383838,2);c.text(200,46,">",0x383838,2);c.button(10,22,140,15,layout.tr("SELECT Rename","SELECT Name"));break;
        case Workstation::smithing:c.text(83,46,"+",0x383838,2);c.text(160,46,"+",0x383838,2);c.text(237,46,">",0x383838,2);break;
        case Workstation::brewing:c.text(80,25,layout.tr("Fuel","Brennstoff"),0x555555);c.text(174,25,layout.tr("Ingredient","Zutat"),0x555555);break;
        case Workstation::stonecutter:c.text(157,46,">",0x383838,2);c.button(10,24,84,30,layout.tr("Recipes","Rezepte"));break;
        case Workstation::merchant:{
            c.button(0,0,80,28,layout.tr("< Prev","< Zurück"));
            c.button(80,0,160,28,v.trade_count?"Trade "+std::to_string(v.trade_index+1)+"/"+std::to_string(v.trade_count):layout.tr("No offers","Keine Angebote"),v.trade_selected==int32_t(v.trade_index),v.trade_known&&v.trade.available);
            c.button(240,0,80,28,layout.tr("Next >","Weiter >"));
            if(v.trade_known){
                auto cost=std::to_string(v.trade.adjusted_a)+"x "+item_name(v.trade.offer.base_a);
                if(v.trade.offer.cost_b.count)cost+=" + "+std::to_string(v.trade.offer.cost_b.count)+"x "+item_name(v.trade.offer.cost_b);
                c.text(12,31,cut(cost,49),0x383838);
                c.text(12,41,cut("Result: "+std::to_string(v.trade.offer.result.count)+"x "+item_name(v.trade.offer.result),49),v.trade.available?0x24581f:0x8c3424);
            }
            c.text(145,60,">",0x383838,2);break;
        }
        case Workstation::enchanting:
            for(size_t i=0;i<3;++i){
                const auto& option=v.enchant_choices[i];
                c.button(int(i)*107,0,i==2?106:107,28,option.known?"Level "+std::to_string(option.cost):layout.tr("Unavailable","Nicht verfügbar"),false,option.known);
            }
            for(size_t i=0;i<3;++i){
                const auto& option=v.enchant_choices[i];
                if(option.known&&!option.clue_name.empty())c.center(int(i)*107+53,30,cut(option.clue_name+" "+std::to_string(option.level),16),0x555555);
            }
            break;
        default:break;
        }
    }
    for(size_t i=0;i<v.count&&i<v.cells.size();++i){
        const auto& cell=v.cells[i];const int x=cell.x,y=cell.y,w=cell.w,h=cell.h;
        c.box(x,y,w-1,h-1,0x373737);
        c.box(x+1,y+1,w-3,h-3,cell.actionable?0x8b8b8b:0x6a6a6a);
        if(!c.sprite("sprites/container/slot",x,y,w-1,h-1)){
            c.box(x+1,y+1,w-3,1,0x575757);c.box(x+1,y+1,1,h-3,0x575757);
            c.box(x+1,y+h-3,w-3,1,0xffffff);c.box(x+w-3,y+1,1,h-3,0xffffff);
        }else if(!cell.actionable){
            c.box(x,y,w-1,1,0x454545);c.box(x,y,1,h-1,0x454545);
        }
        if(!v.remote_menu&&cell.known&&!cell.item.count){
            const char* placeholder=cell.slot==5?"sprites/container/slot/helmet":cell.slot==6?"sprites/container/slot/chestplate":
                cell.slot==7?"sprites/container/slot/leggings":cell.slot==8?"sprites/container/slot/boots":
                cell.slot==45?"sprites/container/slot/shield":nullptr;
            if(placeholder)c.sprite(placeholder,x+(w-16)/2,y+(h-16)/2,16,16);
        }
        if(i==focus||cell.selected){
            const auto border=i==focus?0xffffff:0x9bd57b;
            c.box(x,y,w-1,2,border);c.box(x,y+h-3,w-1,2,border);
            c.box(x,y,2,h-1,border);c.box(x+w-3,y,2,h-1,border);
        }
        draw_stack(c,cell.item,cell.known,x+1,y+1,w-3,h-2,icon,context,cell.durability_max,cell.predicted?nullptr:stack_icon);
    }
    const int tip_y=v.chest_rows?208:craft||station?198:169;
    c.box(9,tip_y,302,18,0x323232);
    if(v.server_directed_pending)c.text(14,tip_y+5,layout.tr("Waiting for actual server slots...","Warte auf echte Server-Slots..."),gold);
    else if(v.server_directed_timeout)c.text(14,tip_y+5,layout.tr("No update; reopen or reconnect.","Keine Antwort; neu öffnen / verbinden."),gold);
    else if(focus<v.count&&focus<v.cells.size()){
        const auto& cell=v.cells[focus];
        std::string label=!cell.known?layout.tr("Loading item...","Lade Item..."):cell.item.count?item_name(cell.item):layout.tr("Empty slot","Leerer Platz");
        if(cell.known&&cell.item.count&&cell.durability_max&&cell.item.damage<=cell.durability_max)
            label+=" ("+std::to_string(cell.durability_max-cell.item.damage)+"/"+std::to_string(cell.durability_max)+")";
        if(cell.known&&cell.item.map_present)label+=" #"+std::to_string(cell.item.map_id);
        if(cell.known&&cell.item.banner_present)label+=" / "+std::to_string(cell.item.banner_layers.size())+" patterns";
        if((cell.known&&cell.item.count)||(v.cursor_known&&v.cursor.count)){
            auto info=inventory_detail_button(v);c.button(info.x,info.y,info.w,info.h,layout.tr("Info >","Info >"));
            c.text(80,tip_y+5,cut(label,37),white);
        }else c.text(14,tip_y+5,cut(label,craft||v.chest_rows||station?32:46),white);
    }
    if(v.remote_menu&&!v.chest_rows&&!station){
        c.button(10,189,63,25,layout.tr("< Prev","< Zurück"),false);
        c.button(247,189,63,25,layout.tr("Next >","Weiter >"),false);
        c.center(160,198,"Page "+std::to_string(v.page+1)+"/"+std::to_string(v.pages),0x383838);
    }
    if(v.cursor_known&&v.cursor.count){
        const int cy=(craft||station)&&!v.chest_rows?216:208;
        c.box(195,cy,20,20,0x8b8b8b);
        draw_stack(c,v.cursor,true,196,cy+1,18,18,icon,context,v.cursor_durability_max,v.cursor_predicted?nullptr:stack_icon);
    }
    c.button(228,216,82,16,layout.tr("A Close","A Schliessen"),false);
    if(spread)c.text(124,225,layout.tr("Drag items","Items ziehen"),0x383838);
    else if(quick)c.text(124,225,layout.tr("Transfer","Transfer"),0x383838);
    uint32_t map_id=0;if(!quick&&!split&&!spread&&inventory_map_id(v,focus,map_id))c.button(124,216,66,20,layout.tr("Map","Karte"));
    if(v.creative_available)c.button(9,216,110,20,layout.tr("Creative items","Kreativ-Items"));
    else if(v.guide_available)c.button(9,216,110,20,v.server_recipe_ghost?layout.tr("Recipe preview","Vorschau"):v.server_recipes_available?layout.tr("Recipe book","Rezeptbuch"):layout.tr("Recipe guide","Rezeptanleitung"),false,true);
    if(v.server_recipe_pending)c.text(120,218,layout.tr("Waiting...","Warte..."),0x383838);
    else if(v.server_recipe_ghost)c.text(120,218,layout.tr("Check items","Items prüfen"),0x8c3424);
    else if(v.server_recipe_timeout)c.text(120,218,layout.tr("No response","Keine Antwort"),0x8c3424);
    else if(!v.chest_rows&&!station)c.text(12,228,cut(detail.empty()?"ZL+B Drop / ZL+X Offhand":detail,33),0x383838);
}
void launcher_hud(uint16_t* lower,int slot,bool textured,const std::string& note,
                  const TouchHud& hud,const Gameplay* game,const std::string& stats,const std::string& mod_stats,
                  UiItemIcon icon,void* context,const NoticeView& notices,bool extension_keys_available,UiStackIcon stack_icon){
    Canvas c{nullptr,lower};
    c.box(0,0,320,240,bg);
    c.box(0,0,162,122,ink);
    if(!hud.touch_controls){
        c.text(10,13,game?"PLAY":"LOCAL",white,game?2:1);
        const auto view=TouchHud::view_toggle;c.button(view.x,view.y,view.w,view.h,hud.view==Perspective::first?hud.layout.tr("View","Sicht"):hud.view==Perspective::rear?"3rd":"Front",hud.view!=Perspective::first);
        const auto t=TouchHud::touch_toggle;c.button(t.x,t.y,t.w,t.h,"Touch");
        const auto shortcut=game?held_item_shortcut(*game):HeldItemShortcut{};
        const bool map_available=shortcut.kind==HeldItemShortcutKind::map;
        const bool book_available=shortcut.kind==HeldItemShortcutKind::writable_book;
        c.text(10,40,cut(std::string(button_names[hud.layout.bindings[8]])+"/"+button_names[hud.layout.bindings[7]]+" "+hud.layout.tr("Hotbar","Leiste"),map_available||book_available?10:16),lime);
        if(map_available||book_available){const auto r=TouchHud::map_preview;c.button(r.x,r.y,r.w,r.h,map_available?hud.layout.tr("Map","Karte"):hud.layout.tr("Book","Buch"));}
        if(extension_keys_available){auto keys=TouchHud::mod_keyboard_toggle;c.button(keys.x,keys.y,keys.w,keys.h,hud.layout.tr("Keys","Tasten"));}
        c.text(10,56,cut(std::string(button_names[hud.layout.bindings[11]])+"/"+button_names[hud.layout.bindings[12]]+" "+hud.layout.tr("Use / Hit","Nutzen"),map_available||book_available?10:16),muted);
    }else{
        auto pad=[&](HudRect r,const char* label){
            c.box(r.x,r.y,r.w,r.h,tile);
            c.box(r.x+r.w/2-1,r.y+4,2,r.h-8,edge);
            c.box(r.x+5,r.y+r.h/2-1,r.w-10,2,edge);
            c.center(r.x+r.w/2,r.y+3,label,lime);
            c.center(r.x+r.w/2,r.y+r.h-10,"DOWN",muted);
            c.text(r.x+6,r.y+r.h/2-9,"<",white);c.text(r.x+r.w-12,r.y+r.h/2-9,">",white);
        };
        pad(hud.layout.touch[0],hud.layout.tr("MOVE","LAUFEN"));pad(hud.layout.touch[1],hud.layout.tr("LOOK","KAMERA"));
    }
    if(game){
        const auto inv=TouchHud::inventory,craft=TouchHud::craft;
        c.button(inv.x,inv.y,inv.w,inv.h,game->mount_inventory_pending()?hud.layout.tr("Wait","Warte"):game->mount_inventory_available()?hud.layout.tr("Mount","Reittier"):hud.layout.tr("Items","Inventar"),false,!game->mount_inventory_pending());
        c.button(craft.x,craft.y,craft.w,craft.h,hud.layout.tr("Craft","Bauen"));
    }else if(!hud.touch_controls){
        c.text(10,72,"C Stick   Look",muted);
        c.text(10,88,"Circle    Move",muted);
    }
    const auto menu=TouchHud::menu;
    c.button(menu.x,menu.y,menu.w,menu.h,hud.layout.tr("Menu","Menü"));
    const auto chat=TouchHud::chat;
    if(game){c.button(chat.x,chat.y,chat.w,chat.h,"Chat");const auto server=TouchHud::server;c.button(server.x,server.y,server.w,server.h,"Info");}
    if(hud.visible&&hud.touch_controls){
        auto button=[&](HudRect r,const char* label,bool on=false){c.button(r.x,r.y,r.w,r.h,label,on);};
        button(hud.layout.touch[2],hud.layout.tr("Jump","Sprung"));button(hud.layout.touch[3],hud.layout.tr("Use","Nutzen"));button(hud.layout.touch[4],hud.layout.tr("Hit","Hieb"));
        button(hud.layout.touch[5],hud.layout.tr("Run","Rennen"),hud.sprint);button(hud.layout.touch[6],hud.layout.tr("Sneak","Ducken"),hud.sneak);button(TouchHud::touch_exit,"Pad");
    }else if(hud.visible){
        auto toggle=[&](HudRect r,const char* label,bool on){
            c.button(r.x,r.y,r.w,r.h,"",on,on);
            c.text(r.x+12,r.y+17,label,white,2);
            c.box(r.x+95,r.y+13,36,22,ink);
            c.center(r.x+113,r.y+20,on?hud.layout.tr("ON","AN"):hud.layout.tr("OFF","AUS"),on?lime:muted);
        };
        toggle(TouchHud::l3,hud.layout.tr("Sprint","Sprint"),hud.sprint);
        toggle(TouchHud::crouch,hud.layout.tr("Sneak","Ducken"),hud.sneak);
    }
    c.center(160,123,cut(notices.title.empty()?note:notices.title,49),gold);
    if(!notices.subtitle.empty())c.center(160,133,cut(notices.subtitle,49),white);
    else if(!notices.boss.empty()){
        const Color bars[]={0xf28ac9,0x569bff,0xf56b60,0x8abe49,0xf4dd52,0xc17af3,white};
        const auto col=bars[std::min<unsigned>(notices.boss_color,6)];
        c.center(160,132,cut(notices.boss,49),col);c.box(30,140,260,3,ink);
        c.box(30,140,int(260*std::clamp(notices.boss_progress,0.f,1.f)),3,col);
    }
    if(!notices.action.empty())c.center(160,143,cut(notices.action,49),white);
    if(!notices.chat.empty())c.center(160,153,cut(notices.chat,49),white);
    if(game)c.text(10,163,cut(stats,49),lime);
    else{c.text(12,163,"Choose a block",lime);c.text(226,163,textured?"Atlas":"Flat colors",muted);}
    if(game&&game->mount_jump_available()&&game->mount_jump_charge()>0){
        c.text(8,172,hud.layout.tr("Mount jump charge","Reittier Sprungkraft"),lime);
        c.box(140,173,170,5,ink);c.box(140,173,int(170*std::clamp(game->mount_jump_charge(),0.f,1.f)),5,green);
    }else if(!mod_stats.empty())c.text(10,172,cut(mod_stats,49),white);
    const Color colors[]={0x8abe49,0x98a6b0,0xdeaa65};
    // Keep established 36px touchscreen hit positions. Authenticated original
    // GUI art is optional and may be overridden by a selected resource pack.
    const bool native_hotbar=game&&c.sprite("sprites/hud/hotbar",0,180,320,40);
    bool native_selected=false;
    if(native_hotbar&&slot>=0&&slot<9)native_selected=c.sprite("sprites/hud/hotbar_selection",36*slot-1,178,38,43);
    for(int i=0;i<9;++i){
        if(!native_hotbar)c.button(36*i,180,i==8?32:36,56,"",slot==i);
        else if(slot==i&&!native_selected){
            c.box(36*i,180,i==8?32:36,2,lime);c.box(36*i,218,i==8?32:36,2,lime);
            c.box(36*i,180,2,40,lime);c.box(36*i+(i==8?30:34),180,2,40,lime);
        }
        if(game){
            ItemStack item{};bool predicted=false;
            bool known=game->hotbar_item(size_t(i),item,predicted);
            draw_stack(c,item,known,i*36+3,183,i==8?26:30,34,icon,context,known?game->item_max_damage(item):0,predicted?nullptr:stack_icon);
        }else cube(c,36*i+7,190,2,colors[i%3]);
        c.text(i*36+14,native_hotbar?224:218,std::to_string(i+1),slot==i?lime:white);
    }
}
}
