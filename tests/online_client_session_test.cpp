// Neutral loopback fixture only: exercises the actual shared application
// session without any account/service credential or actual Minecraft server.
#include "client_session.hpp"
#include "connection_dial.hpp"
#include "neutral_online_provider.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <thread>
using namespace mc;
static BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(section_position(x,y,z)),v!=0,v!=0};}
int main(int argc,char** argv){
    assert(argc==2||argc==3);const bool utf8_command=argc==3&&std::string(argv[2])=="utf8-command";const bool signed_command=utf8_command||(argc==3&&std::string(argv[2])=="signed-command"),native_extension=argc==3&&std::string(argv[2])=="native-extension",cookie_transfer=argc==3&&std::string(argv[2])=="cookie-transfer",preconnected=argc==3&&std::string(argv[2])=="778-dial",sign_editor=argc==3&&std::string(argv[2])=="sign-editor",recipe_preferences=argc==3&&std::string(argv[2])=="recipe-preferences",rich_links=argc==3&&std::string(argv[2])=="rich-links",notice_wake=argc==3&&std::string(argv[2])=="notice-wake";const uint32_t protocol=preconnected?778:argc==3&&!signed_command&&!native_extension&&!cookie_transfer&&!sign_editor&&!recipe_preferences&&!rich_links&&!notice_wake?uint32_t(std::atoi(argv[2])):779;
    NeutralProvider provider;if(utf8_command)provider.expected_signed_argument=u8"Grüß dich";provider.make_neutral_certificate();provider.legacy_mode=protocol==767||protocol==777||protocol==774;
    World world{1024*1024,16};Gameplay game;ModRegistry registry;ClientSession session;
    Endpoint endpoint{"127.0.0.1",uint16_t(std::atoi(argv[1]))};
    if(native_extension)assert(session.set_native_server_notices(true));
    assert(!session.begin_online(endpoint,provider,world,game,registry,false));
    if(protocol==778){
        if(preconnected){
            ConnectionDialJob cancelled(endpoint,1);cancelled.cancel();cancelled.run();assert(cancelled.done()&&!cancelled.ready());
            ConnectionDialJob status(endpoint,2);std::thread dial([&]{status.run();});dial.join();
            assert(status.done()&&status.ready()&&status.matches(endpoint,2));
            Endpoint different=endpoint;different.port++;
            assert(!session.begin_status_preconnected(different,status,2)&&status.ready());
            assert(!session.begin_status_preconnected(endpoint,status,1)&&status.ready());
            assert(session.begin_status_preconnected(endpoint,status,2)&&!status.ready());
        }else assert(session.begin_status(endpoint));
        for(unsigned n=0;n<1000&&session.state()!=State::status_done;++n){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        ServerStatus info;assert(session.server_status(info)&&info.protocol==778&&session.status_protocol_matches());
        assert(!session.begin_online(endpoint,provider,world,game,registry,true,3000,779));
    }
    if(preconnected){
        ConnectionDialJob login(endpoint,3);std::thread dial([&]{login.run();});dial.join();assert(login.ready()&&provider.requests==0);
        assert(!session.begin_online_preconnected(endpoint,login,2,provider,world,game,registry,true)&&login.ready()&&provider.requests==0);
        assert(session.begin_online_preconnected(endpoint,login,3,provider,world,game,registry,true)&&!login.ready());
    }else assert(session.begin_online(endpoint,provider,world,game,registry,true,3000,protocol==778?0:protocol));
    assert(session.selected_protocol()==protocol);
    bool pending=false,configuration_notice_seen=false;
    for(int i=0;i<1000&&!(session.dimension_joined()&&game.ready()&&session.sections_received()==2);++i){
        assert(!session.play_ready());
        if(!session.pump()){std::fprintf(stderr,"session %s\n",session.error().c_str());std::abort();}
        if(notice_wake&&!configuration_notice_seen){
            ServerDialog779 dialog;if(session.pending_server_dialog(dialog)&&dialog.title=="Configuration notice"){
                assert(dialog.supported&&dialog.body=="Neutral config body"&&dialog.close_button_allowed);
                assert(!session.dismiss_server_dialog(dialog.revision,dialog.connection_generation+1,true));
                assert(session.dismiss_server_dialog(dialog.revision,dialog.connection_generation,true));
                configuration_notice_seen=true;
            }
        }
        if(session.waiting_online_join()){pending=true;assert(!session.online_authorized()&&!session.dimension_joined()&&!game.ready());}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(pending&&session.online_authorized()&&session.dimension_joined()&&session.world_metadata().secure_chat&&game.ready()&&world.section_count()==2);
    assert(registry.find_id("minecraft:dimension_type",0)&&world.block(-31,0,48)==7);
    assert(registry.find_id("minecraft:dimension_type",0)->name=="minecraft:overworld");
    Input input{};input.forward=1;input.jump=true;assert(game.update(.05,input,{&world,query})==1);
    assert(session.play_ready()&&!session.play_ready());
    if(protocol==767){
        for(int i=0;i<50&&!game.player_inventory_slot_known(36);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(game.player_inventory()[36].item==75&&game.player_inventory()[36].count==3&&game.player_inventory()[37].item==1050);
        assert(game.request_click(36,0,0));for(int i=0;i<50&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        std::puts("1.21.1 exact raw-stack ordinary inventory transaction PASS");
    }
    if(protocol==777){
        assert(session.registry_tags().at("minecraft:item").at("minecraft:fixture_items")==std::vector<uint32_t>({175,1075}));
        assert(session.registry_tags().at("minecraft:fluid").at("minecraft:water")==std::vector<uint32_t>({1}));
        for(int i=0;i<50&&!game.player_inventory_slot_known(36);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(game.player_inventory()[36].item==175&&game.player_inventory()[36].count==3&&game.player_inventory()[37].item==1075);
        assert(game.request_click(36,0,0));
        for(int i=0;i<50&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        std::puts("26.3 normalized ordinary inventory transaction PASS");
    }

    if(native_extension){for(int i=0;i<20&&session.native_server_notice().empty();++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.native_server_notice()=="Neutral plugin notice"&&!session.set_native_server_notices(false));}
    if(cookie_transfer){
        ServerTransferOffer offer{};
        for(int i=0;i<100&&!session.pending_transfer(offer);++i){if(!session.pump()&&!session.pending_transfer(offer))break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.pending_transfer(offer)&&offer.destination.host=="fixture.example"&&offer.destination.port==25566);
        // Pump once more to observe actual EOF. Offer survives connection end.
        for(int i=0;i<20&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.pending_transfer(offer));
        Endpoint accepted{"unchanged",1};assert(!session.consume_transfer(offer.connection_generation,false,accepted)&&accepted.host=="unchanged");
        assert(!session.consume_transfer(offer.connection_generation+1,true,accepted));
        assert(session.consume_transfer(offer.connection_generation,true,accepted)&&!session.active()&&accepted.host=="fixture.example"&&accepted.port==25566&&!session.pending_transfer(offer));
        std::puts("generation-bound explicit transfer consumption with no automatic connection PASS");
    }
    if(notice_wake){
        assert(configuration_notice_seen);ServerDialog779 dialog;
        for(int i=0;i<100&&(!session.pending_server_dialog(dialog)||!session.observed_movement(true).sleeping);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(dialog.supported&&dialog.title=="Registered notice"&&dialog.body=="Neutral registered body"&&dialog.close_button_allowed);
        assert(session.dismiss_server_dialog(dialog.revision,dialog.connection_generation,true)&&!session.pending_server_dialog(dialog));
        assert(game.set_movement_tuning(session.observed_movement(true))&&game.sleeping()&&game.request_wake()&&game.wake_pending());
        for(int i=0;i<100&&game.wake_pending();++i){assert(session.pump());assert(game.set_movement_tuning(session.observed_movement(true)));std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(!game.sleeping()&&!game.wake_pending());assert(game.update(.05,{}, {&world,query})==1);
    }
    if(rich_links){
        assert(session.server_links().entries.size()==1&&session.server_links().entries[0].url=="https://example.invalid/config");
        const auto initial_revision=session.server_links().revision;
        for(int i=0;i<100&&(!game.player_inventory_slot_known(9)||!game.slots()[9].count);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.server_links().revision>initial_revision&&session.server_links().entries.size()==1&&session.server_links().omitted==1&&session.server_links().entries[0].label=="Custom");
        assert(game.slots()[9].item==9&&game.slots()[9].count==2&&!game.slots()[9].hashable()&&game.cursor().count==0);
        assert(game.request_server_directed_click(9,0,0)&&game.server_directed_pending());
        assert(game.slots()[9].count==2&&game.cursor().count==0);
        for(int i=0;i<100&&game.server_directed_pending();++i){
            assert(session.pump());if(game.cursor().count==2&&game.slots()[9].count==0)game.update(.05,{}, {&world,query});
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        assert(!game.server_directed_pending()&&game.cursor().item==9&&game.cursor().count==2&&!game.cursor().hashable()&&!game.slots()[9].count);
        assert(game.request_server_directed_click(10,0,0)&&game.server_directed_pending()&&game.cursor().count==2&&!game.slots()[10].count);
        for(int i=0;i<100&&game.server_directed_pending();++i){
            assert(session.pump());if(!game.cursor().count&&game.slots()[10].count==2)game.update(.05,{}, {&world,query});
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        assert(!game.server_directed_pending()&&!game.cursor().count&&game.slots()[10].item==9&&game.slots()[10].count==2&&!game.slots()[10].hashable());
    }
    if(recipe_preferences){
        for(int i=0;i<100&&(!session.recipe_book_settings().known||!game.server_recipe_by_id(42));++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        PendingBookRead779 book;
        for(int i=0;i<100&&!session.pending_book_reader(book);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.pending_book_reader(book)&&book.book&&book.hand==0&&book.book->title=="Safe title"&&book.book->pages==std::vector<std::string>({"Neutral page","Filtered page"}));
        assert(!session.close_book_reader(book.revision,book.connection_generation+1,book.world_generation)&&session.close_book_reader(book.revision,book.connection_generation,book.world_generation)&&!session.pending_book_reader(book));
        const auto generation=session.connection_generation();
        assert(session.recipe_book_settings().known&&!session.recipe_book_settings().open[0]&&game.server_recipe_by_id(42));
        assert(!session.send_recipe_book_settings(0,true,true,generation+1)&&!session.mark_recipe_viewed(999,generation));
        assert(session.send_recipe_book_settings(0,true,true,generation)&&!session.recipe_book_settings().open[0]);
        assert(session.mark_recipe_viewed(42,generation)&&session.recipe_viewed_locally(42)&&!session.mark_recipe_viewed(42,generation));
        for(int i=0;i<100&&!session.recipe_book_settings().open[0]&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.recipe_book_settings().open[0]&&session.recipe_book_settings().filtering[0]);
        assert(session.send_recipe_book_settings(0,false,true,generation)&&session.recipe_book_settings().open[0]);
    }
    if(sign_editor){
        PendingSignEdit779 offer;
        for(int i=0;i<100&&!session.pending_sign_editor(offer);++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.pending_sign_editor(offer)&&offer.editable&&offer.target.front&&offer.target.pos.x==-31&&offer.lines[0]=="Original");
        auto lines=offer.lines;lines[0]="Edited";lines[1]=u8"Grüße";
        assert(!session.respond_sign_editor(offer.revision+1,offer.connection_generation,offer.world_generation,true,true,lines));
        assert(!session.respond_sign_editor(offer.revision,offer.connection_generation,offer.world_generation+1,true,true,lines));
        assert(!session.respond_sign_editor(offer.revision,offer.connection_generation,offer.world_generation,true,false,lines));
        assert(session.respond_sign_editor(offer.revision,offer.connection_generation,offer.world_generation,true,true,lines)&&!session.pending_sign_editor(offer));
        for(int i=0;i<20&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        std::puts("server-directed sign editor generation/confirmation and no local mutation PASS");
    }
    if(signed_command){
        for(int i=0;i<20;++i){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        assert(session.send_chat_command(utf8_command?u8"/me Grüß dich":"/me neutral proof",session.connection_generation()));
        for(int i=0;i<100&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    }

    for(int i=0;i<10&&session.active();++i){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    std::printf("NEUTRAL_DIGEST %s\n",provider.digest.c_str());
    // Simulated explicit logout of this synthetic epoch closes an active
    // session before further ordinary writes; never reuses prior identity.
    ++provider.epoch;if(session.active()){const auto sent=session.sent_bytes();assert(!session.pump()&&!session.active()&&session.sent_bytes()==sent);}
    session.close();
    if(notice_wake){ServerDialog779 closed;assert(!session.pending_server_dialog(closed));std::puts("actual neutral config/registered notice local dismissal and authoritative sleep/wake PASS");}
    if(rich_links){assert(session.server_links().entries.empty());std::puts("actual neutral links clear and rich cursor authoritative roundtrip PASS");}
    if(native_extension){assert(session.native_server_notice().empty());std::puts("native plugin TTL notice and disconnect retirement PASS");}
    if(preconnected)std::puts("credential-free preconnected status and online dial, stale/cancelled refusal PASS");
    std::puts("normal ClientSession neutral encrypted secure Join, gameplay world and readiness PASS");
}
