#include "multiplayer_panel.hpp"
#include "native_module_preference_panel.hpp"
#include "player_status_ui.hpp"
#include "launcher.hpp"
#include "gui_sprite_catalog.hpp"
#include "map_art_catalog.hpp"
#include <zlib.h>
#include <cassert>
#include <cstdio>
#include <vector>
#include <sstream>
using namespace mc;
using K=LaunchKey;
using P=LaunchPage;
using A=LaunchAction;
#ifdef LAUNCHER_PREVIEW
#include <png.h>
void previews(Launcher l){
    static unsigned char pixels[496][400][3];
    static uint8_t top[400*240*3];
    static uint16_t bottom[320*240];
    launcher_landscape(top);
    for(int y=0;y<240;y++)for(int x=0;x<400;x++)
        for(int i=0;i<3;i++)pixels[y][x][i]=top[(x*240+239-y)*3+2-i];
    auto write=[&](const char* path,bool hud=false){
        if(hud)launcher_hud(bottom,0,true,"",TouchHud{true,true,false,Perspective::first});
        else l.draw(bottom);
        for(int y=0;y<240;y++)for(int x=0;x<320;x++){
            unsigned v=bottom[x*240+239-y];auto* p=pixels[y+256][x+40];
            p[0]=(v>>11)*255/31;p[1]=((v>>5)&63)*255/63;p[2]=(v&31)*255/31;
        }
        png_image img{};img.version=PNG_IMAGE_VERSION;img.width=400;img.height=496;img.format=PNG_FORMAT_RGB;
        assert(png_image_write_to_file(&img,path,0,pixels,0,nullptr));
        if(hud){
            static uint8_t lower[480][640][3];
            for(int y=0;y<480;y++)for(int x=0;x<640;x++)
                for(int channel=0;channel<3;channel++)
                    lower[y][x][channel]=pixels[256+y/2][40+x/2][channel];
            img.width=640;img.height=480;
            assert(png_image_write_to_file(&img,"touchscreen.png",0,lower,0,nullptr));
        }
    };
    write("home.png");l.input(K::y);write("settings.png");
    l.input(K::b);l.input(K::x);write("empty.png");
    l.input(K::x);write("keyboard.png");l.input(K::b);write("editor.png");
    l.input(K::b);l.input(K::b);l.input(K::right);l.input(K::down);l.input(K::down);l.input(K::a);
    write("guide.png");write("hud.png",true);
    std::istringstream s("VLP1\noakridge java normal oak.example.org:25565\nsummit java normal summit.example.org:25566\nEND\n");
    assert(l.servers.load(s));l.page=P::servers;write("servers.png");
}
#endif
int main(){
    { // Ready-state checking never claims missing data or starts another job.
        mc::Launcher l;l.signed_in=true;l.catalog_checking=true;l.catalog_present=false;
        assert(l.input(mc::LaunchKey::a)==mc::LaunchAction::none&&l.page==mc::LaunchPage::home);
        l.page=mc::LaunchPage::resources;
        assert(l.input(mc::LaunchKey::a)==mc::LaunchAction::none&&l.page==mc::LaunchPage::resources);
        assert(l.input(mc::LaunchKey::b)==mc::LaunchAction::none&&l.page==mc::LaunchPage::home);
        l.focus=0;l.catalog_checking=false;l.catalog_present=true;
        assert(l.input(mc::LaunchKey::a)==mc::LaunchAction::none&&l.page==mc::LaunchPage::servers);
    }

    Launcher l;
#ifdef LAUNCHER_PREVIEW
    previews(l);
#endif
    std::vector<uint8_t> t(400*240*3+2,43);
    launcher_landscape(t.data()+1);assert(t.front()==43&&t.back()==43);
    std::vector<uint16_t> fb(320*240+2,13);
    for(auto page:{P::home,P::servers,P::settings,P::editor,P::keyboard,P::help,P::connecting,P::remove_server,P::instances,P::resources,P::mods,P::packages,P::store,P::store_confirm,P::pack_confirm,P::texture_confirm,P::store_search,P::instance_rename,P::bindings,P::touch_layout,P::versions,P::delete_instance_confirm,P::accounts,P::remove_account_confirm,P::cleanup_retired_confirm,P::downloads,P::updates,P::package_actions,P::package_remove_confirm,P::package_recovery,P::package_purge_confirm,P::store_filters}){
        Launcher view;view.page=page;view.draw(fb.data()+1);
        assert(fb.front()==13&&fb.back()==13);
    }
    // A held cursor stack uses an 18px cell: a two-character fallback
    // must not underflow the ellipsis length when official icons are absent.
    InventoryView chest;chest.remote_menu=true;chest.chest_rows=6;chest.cursor_known=true;
    chest.cursor.item=4;chest.cursor.count=3;chest.cursor.complete=true;
    draw_inventory_screen(fb.data()+1,chest,0,"Cursor regression","");
    assert(fb.front()==13&&fb.back()==13);
    // Actual known stack can carry verified compass context; a predicted
    // stack never receives an authoritative target lookup.
    unsigned calls=0;
    auto exact_icon=+[](void* context,const ItemStack& item,int,int,uint16_t*){++*static_cast<unsigned*>(context);assert(item.item==4&&item.count==3);return true;};
    draw_inventory_screen(fb.data()+1,chest,0,"Cursor regression","",nullptr,&calls,false,false,false,exact_icon);assert(calls==1);
    chest.cursor_predicted=true;draw_inventory_screen(fb.data()+1,chest,0,"Cursor regression","",nullptr,&calls,false,false,false,exact_icon);assert(calls==1);
    // Neutral local glyph fixture, not an original copyrighted resource.
    std::string blob="VGF1";auto number=[&](uint32_t value,unsigned n){for(unsigned k=0;k<n;++k)blob+=char(value>>(8*k));};
    number(779,4);number(1,4);number(0x0416,4);number(3,1);number(3,1);number(3,1);number(4,1);
    number(5,2);number(2,2);number(5,2);
    std::istringstream font_input(blob);BitmapFontCatalog font;assert(font.load(font_input,779));
    draw_text_modal(fb.data()+1,"Header\nTabs\n\nЖ\n",TextModal::chat_history,{});auto before_font=fb;
    set_ui_bitmap_font(&font);draw_text_modal(fb.data()+1,"Header\nTabs\n\nЖ\n",TextModal::chat_history,{});
    assert(fb!=before_font&&fb.front()==13&&fb.back()==13);set_ui_bitmap_font(nullptr);
    // Neutral 1x1 GUI sprite fixture: verify owner-projected art actually
    // composites onto the ordinary texture-independent hotbar.
    std::string png="\x89PNG\r\n\x1a\n";auto be32=[](std::string& out,uint32_t v){for(int k=3;k>=0;--k)out+=char(v>>(8*k));};
    auto chunk=[&](const char* type,const std::string& data){be32(png,uint32_t(data.size()));const auto begin=png.size();png.append(type,4);png+=data;be32(png,crc32(0,reinterpret_cast<const Bytef*>(png.data()+begin),uInt(data.size()+4)));};
    std::string ihdr;be32(ihdr,1);be32(ihdr,1);ihdr.append("\x08\x06\x00\x00\x00",5);chunk("IHDR",ihdr);
    std::array<uint8_t,5> raw{0,255,0,0,255};std::array<uint8_t,64> compressed{};uLongf compressed_n=compressed.size();assert(compress(compressed.data(),&compressed_n,raw.data(),raw.size())==Z_OK);chunk("IDAT",std::string(reinterpret_cast<char*>(compressed.data()),compressed_n));chunk("IEND",{});
    std::string gui="VGU1";auto little=[&](uint32_t v,unsigned n){for(unsigned k=0;k<n;++k)gui+=char(v>>(8*k));};
    little(779,4);little(1,4);std::string key="sprites/hud/hotbar";little(key.size(),2);little(png.size(),4);gui+=key;gui+=png;
    GuiSpriteCatalog sprites;std::istringstream gui_input(gui);assert(sprites.load(gui_input,779));
    Gameplay hud_game;assert(hud_game.spawn({.5,1,.5}));TouchHud hud_view;
    launcher_hud(fb.data()+1,0,true,"",hud_view,&hud_game);auto before_gui=fb;
    set_ui_gui_sprites(&sprites);launcher_hud(fb.data()+1,0,true,"",hud_view,&hud_game);
    assert(fb!=before_gui&&fb.front()==13&&fb.back()==13);set_ui_gui_sprites(nullptr);
    // Neutral authored map palette/marker catalog proves actual lower-screen
    // resource composition without distributing any original game art.
    std::string map_blob="VMA1";auto ml=[&](uint32_t value,unsigned n){for(unsigned k=0;k<n;++k)map_blob+=char(value>>(8*k));};
    auto solid=[&](unsigned size,uint8_t r,uint8_t g,uint8_t b){for(unsigned i=0;i<size*size;++i){map_blob+=char(r);map_blob+=char(g);map_blob+=char(b);map_blob+=char(255);}};
    ml(779,4);ml(40,2);solid(64,255,0,0);solid(128,0,0,255);
    for(unsigned i=0;i<40;++i){ml(i,2);solid(8,0,255,0);}
    std::istringstream map_input(map_blob);MapArtCatalog map_art;assert(map_art.load(map_input,779));
    MapPreviewUi map_ui;MapImage779 map_image;assert(map_ui.open(1,1,1,false,-1));map_image.revision=1;map_image.known.set(0);map_image.decorations_known=true;map_image.decorations={{0,0,0,0,{}}};assert(map_ui.refresh(&map_image));
    set_ui_map_art(&map_art);draw_map_preview(fb.data()+1,map_ui,&map_image,{});set_ui_map_art(nullptr);
    auto map_px=[&](int x,int y){return fb[1+x*240+239-y];};assert(map_px(96,36)==0xf800&&map_px(97,36)==0x001f&&map_px(160,100)==0x07e0&&fb.front()==13&&fb.back()==13);

    size_t chat_offset=0;assert(chat_history_console({"Grüße 世界"},chat_offset).find("Grüße 世界")!=std::string::npos);
    TouchKeyboard graphical;assert(graphical.open(KeyboardPurpose::chat,"/help"));
    draw_touch_keyboard(fb.data()+1,graphical,{});
    assert(graphical.touch(70,180)&&graphical.symbols()&&graphical.touch(70,180)&&graphical.accented());
    assert(graphical.key_label_text(0,0)=="ä"&&graphical.touch(16,87)&&graphical.text()=="/helpä");
    graphical.backspace();assert(graphical.text()=="/help");
    assert(graphical.replace_text("Grüße")&&!graphical.replace_text("bad\xc0\x80")&&!graphical.replace_text("A\xe2\x80\xae""B"));
    assert(graphical.touch(70,180)&&!graphical.symbols()&&!graphical.accented());
    assert(!graphical.open(KeyboardPurpose::endpoint,"ä.example"));
    draw_touch_keyboard(fb.data()+1,graphical,{});

    assert(fb.front()==13&&fb.back()==13);
    for(auto modal:{TextModal::chat_history,TextModal::suggestions,TextModal::server_info}){
        draw_text_modal(fb.data()+1,"Header\nTabs\n\n> a\n> b\n",modal,{});
        assert(fb.front()==13&&fb.back()==13);
    }
    SignEditorUi sign;std::array<std::string,4> sign_lines{"Grüße","Line 2","","Long line"};
    assert(sign.sync(1,2,3,7,-60,9,true,true,sign_lines));
    draw_sign_editor(fb.data()+1,sign,{});assert(fb.front()==13&&fb.back()==13);
    ExtensionKeyboard extended;extended.visible=true;draw_extension_keyboard(fb.data()+1,extended,{});
    assert(fb.front()==13&&fb.back()==13);
    draw_death_screen(fb.data()+1,"Wait for server",{});assert(fb.front()==13&&fb.back()==13);

    Launcher failed;failed.connection_error("Verbindung abgelehnt: Grüße\n"+std::string(1000,'x'),"neutral.example:25565",true);
    assert(failed.page==P::connection_error&&failed.connection_error_lines().size()>18);
    failed.input(K::right);assert(failed.connection_error_offset>0);
    failed.draw(fb.data()+1);assert(fb.front()==13&&fb.back()==13);
    assert(failed.input(K::a)==A::retry_connection);failed.input(K::b);assert(failed.page==P::servers);
    failed.connection_error("No retry","",false);assert(failed.input(K::a)==A::none);
    assert(l.input(K::none)==A::none&&l.input(K::b)==A::none);
    assert(l.input(K::touch,20,20)==A::none&&l.page==P::accounts&&l.input(K::a)==A::account);
    l.input(K::down);assert(l.account_selected==1&&l.input(K::a)==A::switch_account);
    l.account_present[1]=true;l.input(K::x);assert(l.page==P::remove_account_confirm);
    l.input(K::b);assert(l.page==P::accounts);l.input(K::x);assert(l.input(K::a)==A::remove_account);
    l.input(K::b);assert(l.page==P::home&&l.input(K::a)==A::none&&l.page==P::accounts);
    l.input(K::b);l.signed_in=true;assert(l.input(K::a)==A::none&&l.page==P::resources);
    l.input(K::b);l.catalog_present=true;assert(l.input(K::a)==A::none&&l.page==P::servers);
    l.input(K::b);assert(l.page==P::home&&l.input(K::touch,40,140)==A::demo);
    assert(l.input(K::touch,275,225)==A::exit_app);
    assert(l.input(K::touch,180,190)==A::none&&l.page==P::resources);
    l.input(K::b);l.input(K::y);assert(l.page==P::settings);
    l.input(K::touch,293,46);assert(l.controls.input.deadzone==16);
    l.input(K::touch,172,46);assert(l.controls.input.deadzone==15);
    l.input(K::touch,33,46);assert(l.controls.input.deadzone==15);
    for(int i=0;i<100;i++)l.input(K::right);
    assert(l.controls.input.deadzone==80);
    l.input(K::x);assert(l.controls.input.deadzone==15);
    l.input(K::touch,293,168);assert(l.controls.volume==45);
    for(int i=0;i<30;i++)l.input(K::right);
    assert(l.controls.volume==100);
    l.input(K::x);assert(l.controls.volume==40);
    assert(l.input(K::y)==A::save_controls);
    assert(l.input(K::account)==A::none&&l.page==P::online_preferences);
    l.input(K::right);assert(l.controls.online.server_distance==9);
    l.input(K::touch,245,36+18);assert(l.controls.online.chat_visibility==1);
    l.input(K::touch,245,36+5*18);assert(l.page==P::skin_parts);
    l.input(K::touch,40,36);assert((l.controls.online.skin_parts&1)==0);
    assert(l.input(K::y)==A::save_controls);l.input(K::b);assert(l.page==P::online_preferences);
    l.input(K::b);assert(l.page==P::settings);assert(l.controls.online.server_distance==9);

    l.input(K::edit);assert(l.page==P::bindings);
    l.input(K::a);assert(l.controls.input.layout.bindings[0]==1);
    l.input(K::y);assert(l.controls.input.layout.sprint_toggle);
    l.input(K::edit);assert(l.page==P::touch_layout);
    l.input(K::touch,20,45);l.input(K::right);
    assert(l.controls.input.layout.touch[0].x==10);
    l.input(K::b);assert(l.page==P::bindings);
    l.input(K::b);assert(l.page==P::settings);
    l.input(K::select);assert(l.controls.input.layout.german);
    assert(l.input(K::y)==A::save_controls);
    l.input(K::b);l.input(K::x);assert(l.page==P::servers&&!l.current());
    assert(l.input(K::a)==A::none);
    l.input(K::touch,40,205);assert(l.page==P::keyboard);
    l.input(K::touch,10,109);l.input(K::touch,155,182);
    assert(l.keyboard.text()=="q:"&&!l.keyboard.symbols());
    l.input(K::a);assert(l.page==P::keyboard&&!l.notice.empty());
    l.input(K::touch,10,85);l.input(K::a);
    assert(l.page==P::editor&&l.editor.ready()&&l.editor.draft().endpoint.port==1);
    l.input(K::x);assert(l.editor.draft().assume_vanilla_779);
    assert(l.input(K::y)==A::save_profile);
    auto id=l.editor.draft().id;assert(l.editor.commit(l.servers,true));
    l.saved_profile(false,id);assert(l.current()&&l.current()->endpoint.host=="q");
    assert(l.input(K::touch,45,43)==A::none&&l.input(K::a)==A::connect);
    assert(l.input(K::edit)==A::none&&l.page==P::editor);
    l.input(K::edit);assert(l.page==P::remove_server);
    l.input(K::b);assert(l.page==P::editor);
    l.input(K::touch,150,170);assert(l.page==P::remove_server);
    assert(l.input(K::a)==A::remove_profile&&l.current());
    l.input(K::b);l.input(K::b);assert(l.page==P::servers);
    {auto copy=l.servers;assert(copy.erase(id)&&!copy.find(id)&&!copy.erase(id));assert(l.current());}
    for(int i=1;i<6;i++){
        ServerProfile p=*l.current();p.id="test"+std::to_string(i);assert(l.servers.upsert(p));
    }
    l.input(K::right);assert(l.selected==3);
    assert(l.input(K::touch,175,134)==A::none&&l.selected==5);
    assert(l.input(K::touch,319,239)==A::none);
    l.input(K::touch,90,54);assert(l.selected==3);
    assert(l.input(K::touch,204,194)==A::connect);
    l.input(K::b);l.resumed=true;
    assert(l.input(K::select)==A::demo);
    assert(l.input(K::touch,95,137)==A::none&&l.page==P::servers);
    l.page=P::connecting;assert(l.input(K::a)==A::none&&l.input(K::b)==A::cancel_probe);
    Launcher slots;slots.active_instance=2;
    slots.input(K::edit);assert(slots.page==P::instances&&slots.focus==2);
    slots.input(K::up);assert(slots.focus==1&&slots.input(K::a)==A::switch_instance&&slots.active_instance==2);
    slots.input(K::touch,40,151);assert(slots.focus==3);
    assert(slots.input(K::touch,150,210)==A::switch_instance);
    assert(slots.input(K::touch,245,210)==A::none&&slots.page==P::instance_rename);
    assert(slots.keyboard.text()=="Instance 3");
    slots.input(K::x);assert(slots.input(K::a)==A::none);
    // Edge-space names are rejected and remain editable.
    assert(slots.page==P::instance_rename);
    slots.input(K::x);assert(slots.input(K::a)==A::rename_instance&&slots.instance_name_draft=="Instance");
    assert(slots.page==P::instances&&slots.instance_names[3]=="Instance 3");
    slots.input(K::b);assert(slots.page==P::home&&slots.focus==4);
    SessionMenu session;draw_session_menu(fb.data()+1,session);
    draw_loading_screen(fb.data()+1,4,9,"Loading",{});assert(fb.front()==13&&fb.back()==13);
    Launcher extension_settings;extension_settings.page=P::bindings;
    extension_settings.input(K::account);assert(extension_settings.page==P::extension_bindings);
    const auto old_key=extension_settings.controls.input.layout.extension_shortcuts[0];
    extension_settings.input(K::a);assert(extension_settings.controls.input.layout.extension_shortcuts[0]!=old_key);
    extension_settings.input(K::x);assert(extension_settings.controls.input.layout.extension_shortcuts==default_extension_shortcuts);
    assert(extension_settings.input(K::y)==A::none&&extension_settings.page==P::extension_key_picker);
    extension_settings.input(K::y);assert(extension_settings.key_picker_extra);const auto extra=extension_extra_keys[34];
    extension_settings.input(K::touch,extra.rect.x+3,extra.rect.y+3);assert(extension_settings.page==P::extension_bindings&&extension_settings.controls.input.layout.extension_shortcuts[0]==extra.usage);
    extension_settings.input(K::y);extension_settings.input(K::b);assert(extension_settings.page==P::extension_bindings&&extension_settings.controls.input.layout.extension_shortcuts[0]==extra.usage);
    extension_settings.input(K::x);assert(extension_settings.controls.input.layout.extension_shortcuts==default_extension_shortcuts);
    extension_settings.input(K::b);assert(extension_settings.page==P::bindings);
    Launcher updates;updates.input(K::y);updates.input(K::touch,275,16);assert(updates.page==P::updates);
    assert(updates.input(K::a)==A::none&&updates.input(K::x)==A::check_app_update);
    updates.update_available=true;assert(updates.input(K::a)==A::stage_app_update);
    updates.update_busy=true;assert(updates.input(K::b)==A::cancel_app_update);
    updates.update_busy=false;updates.update_staged=true;assert(updates.input(K::a)==A::none);
    assert(updates.input(K::y)==A::refresh_update_history&&updates.page==P::update_history);
    Launcher lifecycle;
    lifecycle.input(K::edit);assert(lifecycle.page==P::instances);
    lifecycle.instance_present[1]=false;lifecycle.input(K::down);assert(lifecycle.focus==1);
    lifecycle.input(K::a);assert(lifecycle.page==P::instance_rename&&lifecycle.input(K::a)==A::create_instance);
    lifecycle.input(K::x);assert(lifecycle.input(K::a)==A::duplicate_instance);
    lifecycle.instance_present[1]=true;lifecycle.input(K::select);assert(lifecycle.page==P::delete_instance_confirm);
    lifecycle.input(K::b);assert(lifecycle.page==P::instances);
    lifecycle.input(K::select);assert(lifecycle.input(K::a)==A::delete_instance);
    lifecycle.input(K::up);assert(lifecycle.focus==0);
    lifecycle.versions={{"1.21.1","","","",VersionKind::release,0},{"26.4.1","","","",VersionKind::release,779},{"snapshot","","","",VersionKind::snapshot,0}};
    lifecycle.input(K::edit);assert(lifecycle.page==P::versions&&lifecycle.version_selected==1);
    assert(lifecycle.input(K::a)==A::select_version);
    lifecycle.installed_versions.insert("26.4.1");assert(lifecycle.input(K::select)==A::none&&lifecycle.page==P::versions);
    lifecycle.instance_present.fill(false);lifecycle.input(K::select);assert(lifecycle.page==P::version_remove_confirm&&lifecycle.version_remove_id=="26.4.1");assert(lifecycle.input(K::a)==A::remove_version);lifecycle.instance_present[0]=true;
    assert(lifecycle.visible_versions().size()==1);
    lifecycle.input(K::y);assert(lifecycle.visible_versions().size()==2);
    lifecycle.input(K::up);assert(lifecycle.input(K::a)==A::none&&!lifecycle.notice.empty());
    lifecycle.input(K::y);assert(lifecycle.visible_versions().size()==3);
    lifecycle.input(K::edit);assert(lifecycle.page==P::version_search);lifecycle.keyboard.replace_text("snapshot");lifecycle.input(K::a);
    assert(lifecycle.page==P::versions&&lifecycle.visible_versions().size()==1&&lifecycle.input(K::a)==A::none);
    lifecycle.version_query.clear();
    assert(lifecycle.input(K::x)==A::refresh_versions);lifecycle.version_busy=true;assert(lifecycle.input(K::b)==A::cancel_versions);
    Launcher maintenance;
    maintenance.input(K::edit);assert(maintenance.input(K::y)==A::refresh_instance_exports&&maintenance.page==P::instance_tools);
    maintenance.input(K::a);assert(maintenance.page==P::export_confirm);assert(maintenance.input(K::b)==A::none);
    maintenance.input(K::a);assert(maintenance.input(K::a)==A::export_instance);
    maintenance.input(K::b);maintenance.instance_present[1]=false;maintenance.input(K::down);maintenance.input(K::y);
    maintenance.instance_exports.push_back({"bundle","Example","26.4.1",1024});
    maintenance.input(K::a);assert(maintenance.page==P::import_confirm&&maintenance.input(K::a)==A::import_instance);
    maintenance.input(K::b);maintenance.input(K::b);
    maintenance.input(K::touch,190,185);assert(maintenance.page==P::resources);
    maintenance.input(K::x);assert(maintenance.page==P::clear_source_confirm&&maintenance.input(K::a)==A::clear_source_cache);
    assert(maintenance.page==P::resource_storage);maintenance.obsolete_catalogs={2,4096};
    maintenance.input(K::y);assert(maintenance.page==P::obsolete_catalog_confirm&&maintenance.input(K::a)==A::clear_obsolete_catalogs);
    maintenance.input(K::b);maintenance.input(K::b);maintenance.input(K::account);
    maintenance.input(K::y);assert(maintenance.page==P::repair_certificates_confirm&&maintenance.input(K::a)==A::repair_certificates);
    maintenance.input(K::b);maintenance.input(K::y);
    assert(maintenance.input(K::touch,195,17)==A::view_maintenance_log&&maintenance.page==P::maintenance_log);
    Launcher rename_server;rename_server.page=P::editor;
    assert(rename_server.editor.open_new(rename_server.servers));rename_server.input(K::select);
    assert(rename_server.page==P::server_rename&&rename_server.keyboard.replace_text("Local Survival"));
    rename_server.input(K::touch,9,31);assert(rename_server.keyboard.caret()==0);rename_server.input(K::right);assert(rename_server.keyboard.caret()==1);
    rename_server.input(K::a);assert(rename_server.page==P::editor&&rename_server.editor.draft().display_name=="Local Survival");
    rename_server.input(K::touch,270,90);assert(rename_server.editor.draft().display_name.empty());
    Launcher browser;
    ServerProfile server{};server.id="status_test";server.endpoint={"127.0.0.1",25581};
    assert(browser.servers.upsert(server));browser.input(K::x);
    assert(browser.input(K::select)==A::probe_server);
    browser.server_probe_busy=true;
    assert(browser.input(K::select)==A::cancel_server_probe);
    LauncherServerCheck wrong{};wrong.endpoint="other:25581";browser.server_check(server.id,wrong);
    assert(browser.server_checks.empty());
    LauncherServerCheck found{};found.endpoint="127.0.0.1:25581";found.ok=true;found.latency=1;
    found.status.online=1;found.status.max_players=2;found.status.protocol=779;found.status.version_name="26.4.1";
    for(int i=0;i<12;++i){if(i)found.status.description+='\n';found.status.description+="Neutral status line "+std::to_string(i); }
    found.icon_known=true;found.icon.fill(0);for(size_t i=0;i<found.icon.size();i+=4){found.icon[i]=255;found.icon[i+3]=255;}
    browser.server_check(server.id,found);
    assert(browser.server_checks.at(server.id).status.online==1);browser.draw(fb.data()+1);assert(fb[1+21*240+239-46]==0xf800);
    browser.server_probe_busy=false;assert(browser.input(K::y)==A::none&&browser.page==P::server_details&&browser.current_server_check());
    assert(browser.server_description_lines().size()==12);browser.input(K::touch,236,179);assert(browser.server_detail_offset==6);
    browser.draw(fb.data()+1);assert(fb.front()==13&&fb.back()==13);assert(browser.input(K::select)==A::probe_server);
    assert(browser.input(K::b)==A::none&&browser.page==P::servers);server.endpoint.port=25582;assert(browser.servers.upsert(server)&&!browser.current_server_check());
    Launcher sound;
    sound.page=P::resources;assert(sound.input(K::select)==A::none&&sound.page==P::sound_library);
    assert(sound.input(K::x)==A::download_sound_starter);
    sound.input(K::a);assert(sound.page==P::sound_full_confirm);
    sound.input(K::b);assert(sound.page==P::sound_library);
    sound.input(K::a);assert(sound.input(K::a)==A::download_sound_full);
    sound.sound_library_busy=true;assert(sound.input(K::b)==A::cancel_sound_library);
    sound.sound_library_busy=false;assert(sound.input(K::b)==A::none&&sound.page==P::resources);
    Launcher resources;
    resources.input(K::touch,200,190);assert(resources.page==P::resources);
    assert(resources.input(K::a)==A::download_resources);
    resources.resource_state=ResourceState::working;
    assert(resources.input(K::a)==A::none&&resources.input(K::b)==A::cancel_resources);
    resources.resource_state=ResourceState::complete;
    resources.input(K::edit);assert(resources.page==P::downloads);
    resources.version_busy=true;assert(resources.input(K::touch,250,104)==A::cancel_versions);
    resources.store_busy=true;assert(resources.input(K::touch,250,162)==A::cancel_store);
    assert(resources.input(K::b)==A::none&&resources.page==P::resources);
    assert(resources.input(K::b)==A::none&&resources.page==P::home);
    Launcher retired;retired.input(K::edit);retired.retired_count=2;retired.retired_bytes=8192;
    retired.input(K::touch,270,16);assert(retired.page==P::instance_tools);
    retired.input(K::select);assert(retired.page==P::cleanup_retired_confirm);
    retired.input(K::b);assert(retired.page==P::instances);
    retired.input(K::account);assert(retired.input(K::a)==A::cleanup_retired_instances);
    Launcher library;library.page=P::packages;LocalPackage package{};
    package.filename="fixture.zip";package.name="Fixture";package.kind=PackageKind::resource;package.valid=true;
    library.packages.push_back(package);
    library.input(K::account);assert(library.page==P::package_actions);
    assert(library.input(K::y)==A::toggle_package&&!library.package_enable_target);
    library.input(K::x);assert(library.page==P::package_remove_confirm);
    library.input(K::b);assert(library.page==P::package_actions);
    library.input(K::x);assert(library.input(K::a)==A::retire_package);
    library.retired_packages={{"fixture.zip","fixture.zip",1024,true},{"1-fixture.zip","fixture.zip",2048,true}};
    library.input(K::edit);assert(library.page==P::package_recovery);
    library.input(K::down);assert(library.retired_package_selected==1&&library.retired_package()->retired_name=="1-fixture.zip");
    library.input(K::x);assert(library.page==P::package_purge_confirm);
    library.input(K::b);assert(library.input(K::a)==A::restore_package);
    library.active_instance=1;assert(!library.package_recovery_available());
    Launcher inspect;inspect.page=P::packages;
    LocalPackage jar{};jar.filename="example.jar";jar.name="Example";jar.kind=PackageKind::fabric;jar.valid=true;jar.enabled=true;
    inspect.packages.push_back(jar);assert(inspect.input(K::a)==A::inspect_native_mod_assets&&inspect.page==P::native_mod_inspection);
    inspect.native_mod_inspect_busy=true;assert(inspect.input(K::b)==A::cancel_native_mod_inspect);
    inspect.native_mod_inspect_busy=false;inspect.native_mod_inspect_ready=true;assert(inspect.input(K::b)==A::none&&inspect.page==P::packages);
    inspect.packages[0].enabled=false;assert(inspect.input(K::a)==A::none);
    Launcher filter;filter.page=P::store;filter.version_name="26.4";filter.store_kind=StoreKind::mod;
    filter.input(K::touch,270,16);assert(filter.page==P::store_filters);
    filter.input(K::touch,80,78);assert(filter.input(K::a)==A::browse_store&&filter.store_filter.game=="26.4"&&filter.store_filter.loader=="fabric");
    filter.page=P::store_confirm;assert(filter.input(K::a)==A::none&&!filter.notice.empty());
    filter.store_dependency_checked=true;assert(filter.input(K::a)==A::download_store);
    filter.page=P::pack_confirm;assert(filter.input(K::y)==A::plan_pack&&filter.pack_include_optional);
    Launcher mods;mods.input(K::touch,285,140);assert(mods.page==P::mods);
    assert(mods.input(K::touch,40,42)==A::none&&mods.mods.has(NativeMod::coordinates));
    mods.input(K::down);mods.input(K::a);assert(mods.mods.has(NativeMod::framerate));
    mods.input(K::touch,40,164);assert(mods.mods.has(NativeMod::server_notices));
    assert(mods.input(K::y)==A::save_mods);
    assert(mods.input(K::x)==A::scan_packages&&mods.page==P::packages);
    assert(mods.input(K::x)==A::scan_packages);
    assert(mods.input(K::y)==A::browse_store&&mods.page==P::store);
    mods.store_busy=true;assert(mods.input(K::a)==A::none&&mods.input(K::b)==A::cancel_store);
    mods.store_busy=false;
    assert(mods.input(K::edit)==A::none&&mods.page==P::store_search);
    mods.input(K::touch,10,109);
    assert(mods.input(K::a)==A::browse_store&&mods.page==P::store&&!mods.store_query.empty());
    mods.store_projects.push_back({"abc","Test","","",""});
    assert(mods.input(K::a)==A::resolve_store);
    mods.page=P::store_confirm;assert(mods.input(K::a)==A::download_store);
    assert(mods.input(K::b)==A::none&&mods.page==P::store);
    assert(mods.input(K::b)==A::none&&mods.page==P::packages);
    assert(mods.input(K::b)==A::none&&mods.page==P::mods);
    assert(mods.input(K::b)==A::none&&mods.page==P::home);
    Launcher packs;packs.page=P::packages;packs.selected_texture="missing.zip";packs.pack_stack={"missing.zip"};
    assert(packs.input(K::select)==A::none&&packs.page==P::local_pack_stack&&!packs.pack_stack_candidate_valid());
    assert(packs.input(K::a)==A::none);
    packs.input(K::select);assert(packs.input(K::a)==A::review_pack_stack&&packs.pack_stack_candidate.empty());
    packs.page=P::texture_confirm;assert(packs.input(K::a)==A::none);
    packs.pack_stack_review_ready=true;assert(packs.input(K::a)==A::save_pack_stack);
    assert(packs.input(K::b)==A::none&&packs.page==P::local_pack_stack);
    assert(packs.input(K::b)==A::none&&packs.page==P::packages);
    LocalPackage zip;zip.filename="pack.zip";zip.valid=true;zip.kind=PackageKind::resource;
    packs.packages.push_back(zip);assert(packs.input(K::a)==A::review_texture);
    LocalPackage second_zip=zip;second_zip.filename="another.zip";
    packs.packages.push_back(second_zip);packs.pack_stack.clear();packs.open_pack_stack();
    assert(packs.input(K::y)==A::none&&packs.pack_stack_candidate.size()==1);
    assert(packs.input(K::y)==A::none&&packs.pack_stack_candidate.size()==2);
    const auto last=packs.pack_stack_candidate.back();packs.input(K::left);
    assert(packs.pack_stack_candidate.front()==last&&packs.pack_stack_candidate_valid());
    packs.input(K::x);assert(packs.pack_stack_candidate.size()==1);
    for(auto& row:packs.packages)row.enabled=false;
    assert(!packs.pack_stack_candidate_valid()&&packs.input(K::a)==A::none);

    Launcher pages;pages.page=P::store;pages.store_projects.resize(12);
    assert(pages.input(K::select)==A::browse_store&&pages.store_offset==12&&pages.store_projects.empty());
    assert(pages.input(K::account)==A::browse_store&&pages.store_offset==0);
    { // Real launcher actions, no fake network readiness or ordinary fallback.
        Launcher fabric;fabric.page=P::mods;
        assert(fabric.input(K::select)==A::none&&fabric.page==P::fabric_profile);
        assert(fabric.input(K::select)==A::none&&fabric.fabric_editor.draft.enabled&&fabric.fabric_editor.draft.target_game=="1.21.1");
        assert(fabric.input(K::touch,100,103)==A::none&&fabric.page==P::fabric_loader);
        assert(fabric.input(K::y)==A::refresh_fabric_loaders);assert(fabric.input(K::touch,245,210)==A::refresh_fabric_loaders);fabric.fabric_loader_busy=true;assert(fabric.input(K::b)==A::cancel_fabric_loaders);fabric.fabric_loader_busy=false;
        fabric.fabric_loader_target="26.4.1";fabric.fabric_loaders={{"0.16.0",true}};
        assert(fabric.input(K::a)==A::none&&fabric.fabric_editor.draft.loader_version.empty());
        fabric.fabric_loader_target="1.21.1";fabric.fabric_loaders={{"0.16.0",true},{"0.17.0-beta",false}};
        assert(fabric.visible_fabric_loaders().size()==1&&fabric.input(K::a)==A::none&&fabric.page==P::fabric_profile&&fabric.fabric_editor.draft.loader_version=="0.16.0");
        assert(fabric.input(K::touch,100,132)==A::none&&fabric.page==P::fabric_api&&fabric.input(K::y)==A::refresh_fabric_apis);
        FabricApiVersion api;api.stable=true;api.file.title="0.116.19+1.21.1";api.file.size=2453994;fabric.fabric_api_target="1.21.1";fabric.fabric_apis={api};
        assert(fabric.input(K::a)==A::none&&fabric.page==P::fabric_profile&&fabric.fabric_editor.draft.complete_selection());
        assert(!fabric.fabric_api_installable()&&fabric.input(K::y)==A::save_fabric_profile);
        fabric.controls.fabric=fabric.fabric_editor.draft;fabric.fabric_editor.open(fabric.controls.fabric); // successful backend receipt only.
        assert(fabric.input(K::touch,100,132)==A::none&&fabric.page==P::fabric_api&&fabric.input(K::select)==A::resolve_fabric_api);
        assert(fabric.input(K::b)==A::none&&fabric.page==P::fabric_profile&&fabric.input(K::x)==A::none&&fabric.page==P::fabric_audit&&fabric.input(K::a)==A::audit_fabric_profile);
        fabric.fabric_audit_busy=true;assert(fabric.input(K::b)==A::cancel_fabric_audit);fabric.fabric_audit_busy=false;
        fabric.page=P::home;fabric.signed_in=fabric.catalog_present=true;fabric.focus=0;assert(fabric.input(K::a)==A::none&&fabric.page==P::fabric_profile); // no silent Vanilla fallback.
        fabric.version_name="26.4.1";fabric.store_kind=StoreKind::mod;fabric.apply_profile_store_filter();assert(fabric.store_filter.game=="1.21.1"&&fabric.store_filter.loader=="fabric");
        fabric.store_kind=StoreKind::resourcepack;fabric.apply_profile_store_filter();assert(fabric.store_filter.game=="26.4.1"&&fabric.store_filter.loader.empty());
        fabric.page=P::settings;fabric.input(K::x);assert(fabric.controls.fabric.enabled&&fabric.controls.fabric.target_game=="1.21.1");
        std::vector<uint16_t> guard(76802,0xdead);for(auto page:{P::fabric_profile,P::fabric_target,P::fabric_loader,P::fabric_api,P::fabric_modules,P::fabric_audit}){fabric.page=page;fabric.draw(guard.data()+1);assert(guard.front()==0xdead&&guard.back()==0xdead);}
    }
    { // Neutral compiled-native menu render; no Java runtime or server capability claim.
        NativeMenuSchema schema;schema.module="native_sample";schema.menu_type="sample:machine";schema.title="Sample Machine";schema.slot_count=1;schema.slots={{0,{20,25,30,30},NativeMenuSlotKind::inventory,native_menu_pickup}};schema.buttons={{"mode","Mode",{90,25,65,30}}};
        NativeMenuPresentation view;view.state.connection=1;view.state.world=0;view.state.revision=1;view.state.window=2;view.state.state=0;view.state.slot_count=1;view.state.joined=view.state.ready=true;view.state.known[0]=true;view.state.action_policy[0]=native_menu_pickup;view.state.button_allowed[0]=true;view.items={{0x10000001u,16,true}};view.status_lines={"Actual observed status", "Second status"};
        NativeMenuUi ui;assert(ui.open(schema,view.state,schema.menu_type,true));NativeMenuFocus focus;uint32_t observed_name=0;
        auto name=[](void* context,uint32_t id){*static_cast<uint32_t*>(context)=id;return std::string("Native Token");};
        std::vector<uint16_t> guard(76802,0xdead);draw_native_menu_screen(guard.data()+1,ui,view,focus,{},nullptr,&observed_name,nullptr,name);assert(observed_name==0x10000001u&&guard.front()==0xdead&&guard.back()==0xdead);
        focus.move_status(view.status_lines.size(),1);assert(focus.status_index==1);view.state.world=1;draw_native_menu_screen(guard.data()+1,ui,view,focus,{},nullptr,&observed_name,nullptr,name);assert(guard.front()==0xdead&&guard.back()==0xdead);
    }
    { // Neutral observed compiled action panel; no fake server effects.
        NativeUiRegistry registry;NativeUiModule module{"native_sample","Sample native","Compiled",NativeUiSupport::native_ready,{{"choice","Choice","Actual observed",NativeUiActionKind::choice,NativeUiContext::authenticated_world,{"One","Two"}}}};
        auto send=[](void*,const NativeUiEvent&){return true;};auto authority=[](void*,const NativeUiEvent& event,bool){return event.connection==1;};
        assert(registry.register_module(module,send,nullptr,nullptr,authority)&&registry.activate(module.id,1,0,true));NativeModuleActionPanel panel;assert(panel.open(registry,module.id,NativeUiContext::authenticated_world,1,0,{{"choice","Observed",true,true,false,0}}));
        std::vector<uint16_t> guard(76802,0xdead);draw_native_module_actions(guard.data()+1,panel,registry,{});assert(guard.front()==0xdead&&guard.back()==0xdead);
        assert(panel.touch(registry,240,225,true,false)&&panel.choosing);draw_native_module_actions(guard.data()+1,panel,registry,{});assert(guard.front()==0xdead&&guard.back()==0xdead);
    }
    { // Saved native action keys never imply a module is running.
        Launcher keys;keys.page=P::extension_bindings;keys.controls.fabric.target_game="1.21.1";keys.controls.fabric.modules={"native_sample"};
        keys.native_ui_modules={{"native_sample","Sample","Compiled exact",NativeUiSupport::native_ready,{{"hold","Hold","Actual",NativeUiActionKind::hold,NativeUiContext::authenticated_world,{}},{"mode","Mode","Not a keybind",NativeUiActionKind::choice,NativeUiContext::authenticated_world,{"One"}}}}};
        assert(keys.input(K::select)==A::none&&keys.page==P::native_module_bindings&&keys.native_binding_rows().size()==1);
        assert(keys.input(K::touch,160,169)==A::none&&keys.page==P::extension_key_picker);keys.input(K::y);const auto extra=extension_extra_keys[12];
        keys.input(K::touch,extra.rect.x+4,extra.rect.y+4);assert(keys.page==P::native_module_bindings&&keys.native_binding_usage==extra.usage&&keys.native_binding_draft.draft.empty());
        assert(keys.input(K::a)==A::none&&keys.native_binding_draft.draft.size()==1&&keys.input(K::y)==A::save_native_ui_bindings);
        keys.controls.native_ui_bindings=keys.native_binding_draft.draft; // backend confirmed durable save.
        keys.native_ui_modules.clear();assert(keys.native_binding_rows().size()==1&&!keys.native_binding_rows()[0].assignable);
        const auto old=keys.native_binding_draft.draft[0].hid_usage;keys.input(K::right);assert(keys.input(K::a)==A::none&&keys.native_binding_draft.draft[0].hid_usage==old);
        assert(keys.input(K::x)==A::none&&keys.native_binding_draft.draft.empty()&&keys.input(K::y)==A::save_native_ui_bindings);
        std::vector<uint16_t> guard(76802,0xdead);keys.draw(guard.data()+1);assert(guard.front()==0xdead&&guard.back()==0xdead);
        assert(keys.input(K::b)==A::none&&keys.page==P::extension_bindings);
    }
    { // Optional exact effect resource callback, never guessed art for unknown ID.
        PlayerStatusUi status;status.effects={{"minecraft:speed",0,100,0},{"Unknown effect #999",0,-1,0}};status.effects_observed=true;
        int received=0;auto effect=[](void* context,std::string_view name,int x,int y,int size,uint16_t* fb){if(name!="minecraft:speed")return false;assert(size==12&&x==8&&y==126);++*static_cast<int*>(context);fb[x*240+239-y]=0xffff;return true;};
        std::vector<uint16_t> guard(76802,0xdead);draw_player_status_modal(guard.data()+1,status,{},effect,&received);assert(received==1&&guard.front()==0xdead&&guard.back()==0xdead);
    }
    {NativeModulePreferencePanel panel;NativeModulePreferenceSpec spec{"sample_native","Sample",{{"show","Show","Local preference","1",NativePreferenceKind::toggle,0,1,1,{}}}};assert(panel.open({spec},{}));
        std::vector<uint16_t> guard(76802,0xdead);draw_native_module_preferences(guard.data()+1,panel,{});assert(guard.front()==0xdead&&guard.back()==0xdead);
        panel.touch(290,48,true);assert(panel.changed());draw_native_module_preferences(guard.data()+1,panel,{});assert(guard.front()==0xdead&&guard.back()==0xdead);}
    {MultiplayerInfo779 info;PlayerUuid779 id{};info.bosses[id]={"Neutral boss",.5f,3,2,0};size_t offset=0;const auto view=multiplayer_panel(info,2,offset,"",[](std::string_view s){return std::string(s);});
        std::vector<uint16_t> guard(76802,0xdead);draw_multiplayer_panel(guard.data()+1,view,{});assert(guard.front()==0xdead&&guard.back()==0xdead);}
    puts("Launcher navigation, touch, editor, settings, instances, resources, mods, search, pack selection, framebuffer guards PASS");
}
