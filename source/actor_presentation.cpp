#include "actor_light.hpp"
#include "actor_presentation.hpp"
#include "actor_metadata.hpp"
#include "actor_trim_binding.hpp"
#include "actor_tether.hpp"
#include "entity_model.hpp"
#include "entity_visual_effects.hpp"
#include <algorithm>
#include <cmath>
#include <memory>
#include <new>
#include <string_view>
namespace mc {
namespace {
template<class Session> auto bind_observed_map(const Session& session,const ItemStack& item,ActorSkinCatalog& actor,MapBackgroundLookup background,MapDecorationLookup decoration,const void* art,unsigned slot,int)->decltype(session.maps().find(item.map_id),bool()){
 if(!item.map_present||!item.item||item.count<=0)return false;
 const auto* map=session.maps().find(item.map_id);if(!map||!map->known.any())return false;
 const auto connection=session.connection_generation(),world=session.world_generation();
 if(actor.map_cached(item.map_id,map->revision,connection,world,slot))return true;
 auto pixels=std::unique_ptr<MapVisualPixels>(new(std::nothrow) MapVisualPixels);if(!pixels)return false;
 build_map_visual779(map->colors,map->known,*pixels);
 if(background||decoration){auto presentation=std::unique_ptr<MapPresentedPixels>(new(std::nothrow) MapPresentedPixels);if(presentation){std::vector<MapVisualMarker> markers;
  if(map->decorations_known){markers.reserve(std::min<size_t>(128,map->decorations.size()));for(const auto& marker:map->decorations){if(markers.size()>=128)break;markers.push_back({marker.type,marker.x,marker.y,marker.rotation});}}
  compose_map_presentation779(*pixels,markers,*presentation,background,decoration,art);return actor.bind_map(item.map_id,map->revision,connection,world,*pixels,presentation.get(),slot);}}
 return actor.bind_map(item.map_id,map->revision,connection,world,*pixels,nullptr,slot);
}
template<class Session> bool bind_observed_map(const Session&,const ItemStack&,ActorSkinCatalog&,MapBackgroundLookup,MapDecorationLookup,const void*,unsigned,long){return false;}
template<class Player> auto observed_local_glide(const Player& player,int)->decltype(player.gliding,bool()){return player.gliding;}
template<class Player> bool observed_local_glide(const Player&,long){return false;}
}
ActorPresentationFrame ActorPresentationBuilder::build(const ClientSession& session,const ModRegistry& registry,
 const Gameplay& game,const LocalVisualTypes& local_visual_types,ItemIcons* item_icons,ActorSkinCatalog& actor_skins,
 const std::map<PlayerUuid779,int>& player_skin_bindings,const PlayerUuid779& local_uuid,bool local_uuid_known,
 Vec3 origin,Vec3 direction,uint64_t now,bool external,bool first_person,bool mining,const ArmorTrimCatalog* trim_catalog,const WorldActorArt* art_catalog,FullVanillaMaterials* materials,MapBackgroundLookup map_background,MapDecorationLookup map_decoration,const void* map_art_context,const ItemStyleCatalog* styles,PotionVisualColor779 potion_colors,int32_t hidden_camera_entity,const WorldLighting* lighting,float daylight,const std::vector<PistonVisualInstance>* pistons){
    ActorPresentationFrame result;
    auto& batch=result.world;auto& textured_actor_ids=result.ids;
    auto& local_textured=result.local;auto& viewmodel_ready=result.viewmodel_ready;auto& custom_textured_count=result.custom;
    std::vector<TexturedVertex> blend;
    auto shade=[&](TexturedMesh& mesh,Vec3 p){multiply_actor_light779(mesh,actor_light_at779(lighting,p.x,p.y,p.z,daylight));};
    auto visual_type=[&](const ModRegistry& actual,std::string_view kind,uint32_t id)->const char*{
        const auto* t=actual.find_id(kind,id);return t?t->name.c_str():local_visual_types.name(kind,id);
    };
        actor_skins.begin_items();
        auto bind_item=[&](const mc::ItemStack& stack,int& tile,bool& block,bool local_stack=false,bool observed=true){
            if(!item_icons||!stack.item||stack.count<=0)return;
            mc::ModTexturePixels pixels{};mc::ItemIconKind kind{};
            const bool styled=observed&&styles&&lookup_observed_item_style779(*styles,registry,*item_icons,stack,pixels,kind,potion_colors);
            if(!styled&&!(local_stack&&observed?item_icons->lookup_stack(stack,pixels,kind):item_icons->lookup_static(stack.item,pixels,kind)))return;
            block=kind==mc::ItemIconKind::block_swatch;
            tile=actor_skins.item_tile(stack.item,pixels,block);
        };
        auto bind_equipment=[&](mc::ActorSkinInput& input,const mc::EntitySurvival779* meta,bool local_stack=false,bool show_armor=true){
            if(!meta)return;
            // Events are time-bounded and separate; a stale damage or swing
            // packet never repeats an animation on every subsequent frame.
            if(meta->animation_known&&meta->animation_at<=now&&now-meta->animation_at<350&&(meta->animation==0||meta->animation==3)){
                input.attack=std::sin(float(now-meta->animation_at)*3.14159265f/350.f);
                input.offhand_attack=meta->animation==3;
            }
            if(meta->hurt_animation_known&&meta->hurt_animation_at<=now&&now-meta->hurt_animation_at<400)
                input.hurt=1.f-float(now-meta->hurt_animation_at)/400.f;
            if(meta->equipment_known&1)bind_item(meta->equipment[0],input.main_hand_tile,input.main_hand_block,local_stack);
            if(meta->equipment_known&2)bind_item(meta->equipment[1],input.off_hand_tile,input.off_hand_block,local_stack);
            if(show_armor)for(unsigned slot=2;slot<=5;++slot)if(meta->equipment_known&(1u<<slot)){
                uint32_t rgb=0;if(observed_item_dye(meta->equipment[slot],rgb,0)){input.armor_dye_known|=uint8_t(1u<<slot);input.armor_dye[slot]=rgb;}
                if(trim_catalog){const auto result_code=bind_observed_actor_trim779(registry,*trim_catalog,actor_skins,meta->equipment[slot],slot,input.armor_trims[slot]);
                    if(result_code!=ActorTrimBind::none)++result.trim_seen;
                    if(result_code==ActorTrimBind::bound)++result.trim_bound;
                }
            }
            const std::string_view type=input.exact_name?input.exact_name:"minecraft:player";
            if(type=="minecraft:player"||type=="minecraft:zombie"||type=="minecraft:skeleton"||type=="minecraft:husk"||type=="minecraft:stray"||type=="minecraft:drowned"||type=="minecraft:frostbite"||type=="minecraft:zombified_piglin"||type=="minecraft:piglin"||type=="minecraft:piglin_brute"||type=="minecraft:wither_skeleton"||type=="minecraft:bogged"||type=="minecraft:parched"||type=="minecraft:giant"){
                input.use_hand=mc::observed_living_use_hand779(meta);
                if(input.use_hand>=0&&(meta->equipment_known&(1u<<input.use_hand)))input.use_pose=mc::held_use_pose779(meta->equipment[input.use_hand]);
            }
        };
        auto distance=[&](const mc::EntityState& e){const auto& p=e.visual_position;const double x=p.x-origin.x,y=p.y-origin.y,z=p.z-origin.z;return x*x+y*y+z*z;};
        std::vector<const mc::EntityState*> nearest;nearest.reserve(game.entities().size());
        for(const auto& e:game.entities())if(e.id!=hidden_camera_entity&&distance(e)<=32.*32.)nearest.push_back(&e);
        std::sort(nearest.begin(),nearest.end(),[&](const auto* a,const auto* b){auto da=distance(*a),db=distance(*b);return da==db?a->id<b->id:da<db;});
        // Preserve the local third-person avatar even in crowded lobbies.
        // A geometry cap, rather than a twelve-actor cap, admits more small
        // models while keeping the same frame and GPU allocation bounds.
        const size_t remote_budget=external&&local_uuid_known?4096-ActorSkinCatalog::actor_vertex_budget:4096;
        // A moving piston mesh is drawn only after the actual matching
        // terrain capture omitted its diagnostic state. Build each complete
        // observed carried model atomically, never partial head/base.
        if(materials&&pistons)for(const auto& instance:*pistons){
            TexturedMesh model;std::vector<TexturedVertex> transparent;bool supported=instance.plan.count>0&&instance.plan.count<=2;
            for(unsigned i=0;supported&&i<instance.plan.count;++i){const auto& part=instance.plan.parts[i];ActorTransform transform;
                transform.position={instance.pos.x+double(part.offset[0]),instance.pos.y+double(part.offset[1]),instance.pos.z+double(part.offset[2])};
                auto out=block_models_.build(part.state,*materials,actor_skins,transform,origin,2048);if(!out.supported||out.mesh.vertices.empty()){supported=false;break;}
                shade(out.mesh,transform.position);auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                model.vertices.insert(model.vertices.end(),out.mesh.vertices.begin(),split);transparent.insert(transparent.end(),split,out.mesh.vertices.end());model.stats.quads+=out.mesh.stats.quads;model.stats.faces+=out.mesh.stats.faces;
            }
            if(!supported||batch.vertices.size()+blend.size()+model.vertices.size()+transparent.size()>remote_budget){result.piston_failures.push_back(instance.pos);continue;}
            batch.vertices.insert(batch.vertices.end(),model.vertices.begin(),model.vertices.end());blend.insert(blend.end(),transparent.begin(),transparent.end());batch.stats.quads+=model.stats.quads;batch.stats.faces+=model.stats.faces;++result.pistons;
        }
        bool remote_map_drawn=false;
        for(const auto* candidate:nearest){
            const auto& e=*candidate;if(textured_actor_ids.size()>=32)break;
            const auto* name=visual_type(registry,"minecraft:entity_type",e.type);
            if(!name||(no_entity_proxy779(name)&&std::string_view(name)!="minecraft:evoker_fangs"))continue;
            const auto* meta=session.survival(e.id);
            if(meta&&meta->visual.flags_known&&(meta->visual.flags&0x20))continue;
            if(std::string_view(name)=="minecraft:item"&&meta&&meta->item_metadata_known&&meta->item_metadata_index==8){
                mc::ActorItemInput item;item.position=e.visual_position;item.count=meta->item_metadata.count;
                item.yaw=float((now+uint64_t(uint32_t(e.id))*37)%3600)*.10f;
                item.bob=.045f*std::sin(float((now+uint64_t(uint32_t(e.id))*31)%2000)*.00314159f);
                bind_item(meta->item_metadata,item.tile,item.block);
                auto out=actor_skins.item_mesh(item,origin);shade(out.mesh,item.position);
                if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                    auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                    batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                    batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                }
                continue;
            }
            const std::string_view entity_type=name;
            if(materials&&(entity_type=="minecraft:falling_block"||entity_type=="minecraft:block_display"||entity_type=="minecraft:tnt")){
                BlockState state=0;ActorTransform transform;bool known=false;PrimedBlockAppearance primed;
                if(entity_type=="minecraft:falling_block"){
                    known=falling_block_state779(meta,state);transform.position=e.visual_position;transform.centered=true;
                }else if(entity_type=="minecraft:tnt"){
                    known=primed_block_appearance779(meta,primed);state=primed.state;transform.position=e.visual_position;transform.centered=true;
                    if(primed.fuse_known&&primed.fuse<10){const double amount=(10-primed.fuse)/10.;const double scale=1.+.25*amount*amount;transform.scale={scale,scale,scale};}
                }else if(meta){const auto* block=meta->scalar_metadata(23);
                    if(block&&block->serializer==14){state=block->value;known=display_transform779(meta,e,origin,transform);}
                }
                if(known){auto out=block_models_.build(state,*materials,actor_skins,transform,origin,2048);
                    if(entity_type!="minecraft:block_display"||!observed_display_brightness779(meta,out.mesh))shade(out.mesh,transform.position);
                    if(entity_type=="minecraft:tnt"&&primed.fuse_known&&(primed.fuse/5)%2==0)for(auto& v:out.mesh.vertices)v.r=v.g=v.b=1.f;
                    if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                        auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                        batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                        batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                    }
                }
                continue;
            }
            if(entity_type=="minecraft:item_display"&&meta&&meta->item_metadata_known&&meta->item_metadata_index==23){
                // Actual stack and observed display transform. The local icon
                // model is an explicit approximation for native item geometry;
                // no local player's compass/recovery target is applied here.
                ActorTransform transform;if(display_transform779(meta,e,origin,transform)){
                    ActorItemInput item;item.projectile=true;item.size=.75f;item.count=1;bind_item(meta->item_metadata,item.tile,item.block);
                    auto out=actor_skins.item_mesh(item,{});
                    if(out.supported&&transform_actor_mesh(out.mesh,transform,origin)&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                        if(!observed_display_brightness779(meta,out.mesh))shade(out.mesh,transform.position);
                        auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                        batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                        batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                    }
                }
                continue;
            }
            if(art_catalog&&std::string_view(name)=="minecraft:painting"&&meta){
                // The networking adapter normalizes registered Holder token
                // to the actual live registry ID. Inline unknown variants
                // are rejected there; never use a guessed variant ordinal.
                PaintingAppearance appearance;
                if(painting_appearance779(meta,appearance)){
                    const auto* key=registry.find_id("minecraft:painting_variant",appearance.variant);
                    if(key)if(const auto* art=art_catalog->painting(key->name)){
                        Vec3 center;if(!painting_center779(e.position,appearance.direction,art->width,art->height,center))continue;
                        auto out=actor_skins.painting_mesh(*art,appearance.direction,center,origin);shade(out.mesh,e.visual_position);
                        if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                            auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                            batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                            batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                        }
                    }
                }
                continue;
            }
            if(art_catalog&&std::string_view(name)=="minecraft:experience_orb"){
                // Original local sprite chosen by actual observed value and
                // matching-version threshold facts. Billboard/tint approximate.
                auto out=actor_skins.experience_orb_mesh(experience_orb_sprite779(meta),e.visual_position,origin,now);
                if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                    auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                    batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                    batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                }
                continue;
            }
            if(std::string_view(name)=="minecraft:item_frame"||std::string_view(name)=="minecraft:glow_item_frame"){
                mc::ItemFrameAppearance frame;
                if(mc::item_frame_appearance(name,meta,frame)){
                    mc::ActorItemInput backing;if(!item_frame_center779(e.position,frame.normal,backing.position))continue;backing.yaw=frame.yaw;backing.pitch=frame.pitch;
                    backing.size=.72f;backing.projectile=true;mc::ItemStack stack;
                    stack.item=std::string_view(name)=="minecraft:item_frame"?1400:1401;stack.count=1;
                    bind_item(stack,backing.tile,backing.block);backing.block=false;
                    auto back=actor_skins.item_mesh(backing,origin);
                    mc::ActorSkinMesh contents;
                    if(frame.item_known&&frame.item.count>0){
                        auto item=backing;item.tile=-1;item.roll=frame.roll;item.size=.47f;
                        item.position={item.position.x+frame.normal.x*.012,item.position.y+frame.normal.y*.012,item.position.z+frame.normal.z*.012};
                        if(!remote_map_drawn&&batch.vertices.size()+blend.size()+back.mesh.vertices.size()+ActorSkinCatalog::map_slots*6<=remote_budget&&bind_observed_map(session,frame.item,actor_skins,map_background,map_decoration,map_art_context,1,0)){
                            // Matching renderer applies (rotation % 4) * 90 degrees to maps.
                            item.size=.98f;item.roll=std::fmod(frame.roll*2.f,360.f);contents=actor_skins.framed_map_mesh(item,origin);remote_map_drawn=contents.supported;
                        }
                        if(!contents.supported){bind_item(frame.item,item.tile,item.block);item.block=false;contents=actor_skins.item_mesh(item,origin);}
                    }
                    if(entity_type!="minecraft:glow_item_frame"){shade(back.mesh,backing.position);shade(contents.mesh,backing.position);}
                    const auto total=back.mesh.vertices.size()+contents.mesh.vertices.size();
                    if(total&&batch.vertices.size()+blend.size()+total<=remote_budget){
                        for(const auto* out:{&back,&contents})if(out->supported){
                            auto split=out->mesh.vertices.begin()+out->mesh.stats.opaque_vertices;
                            batch.vertices.insert(batch.vertices.end(),out->mesh.vertices.begin(),split);blend.insert(blend.end(),split,out->mesh.vertices.end());
                            batch.stats.quads+=out->mesh.stats.quads;batch.stats.faces+=out->mesh.stats.faces;
                        }
                        textured_actor_ids.push_back(e.id);
                    }
                }
                continue;
            }
            // Exact edition/version item mapping for simple projectiles; icon
            // silhouette is a visual approximation, never projectile physics.
            ItemProjectileAppearance projectile;
            if(item_projectile_appearance779(name,meta,projectile)){
                mc::ActorItemInput shot;shot.position=e.visual_position;shot.yaw=e.visual_yaw;shot.pitch=e.visual_pitch;
                shot.size=projectile.size;shot.projectile=true;shot.crossed=projectile.crossed;
                bind_item(projectile.item,shot.tile,shot.block);
                auto out=actor_skins.item_mesh(shot,origin);shade(out.mesh,shot.position);
                if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=remote_budget){
                    auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                    batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                    batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);
                }
                continue;
            }
            mc::Box box{};bool scale=session.verified_avatar_bounds(e,true,box);
            if(!scale&&meta&&(std::string_view(name)=="minecraft:skeleton"||std::string_view(name)=="minecraft:creeper")){
                auto it=meta->attributes.find(30);scale=it!=meta->attributes.end()&&it->second.base==1.0&&it->second.modifiers.empty();
            }
            // Observed type-bound appearance metadata changes only the
            // visual model; gameplay hitbox authority remains independent.
            mc::ActorSkinInput input;input.exact_name=name;input.position=e.visual_position;input.yaw=e.visual_yaw;input.head_yaw=e.head_yaw;
            const auto motion=motion_.sample(e.id,e.visual_position,e.velocity,e.velocity_known,now);
            input.walk_phase=motion.gait;input.ambient_phase=motion.ambient;input.ambient_phase_known=true;input.moving=motion.moving;input.default_adult_scale_verified=scale;input.allow_visual_default=true;input.survival=meta;
            if(entity_type=="minecraft:evoker_fangs")input.effect_progress=observed_fangs_progress779(meta,now);
            input.head_pitch=e.visual_pitch;input.riding=session.vehicle_of(e.id)>=0;input.airborne=!input.riding&&!e.on_ground&&e.velocity_known;
            if(!mc::apply_actor_metadata(input,meta,registry))continue;
            auto proxy=mc::entity_proxy(name,e);
            const float size=input.scale_multiplier*((input.baby_known&&input.baby)||(input.armor_stand_flags_known&&(input.armor_stand_flags&1))?.5f:1.f);
            proxy.width*=size;proxy.height*=size;if(mc::proxy_contains_camera(proxy,origin))continue;
            bind_equipment(input,meta);
            if(std::string_view(name)=="minecraft:player"){
                auto it=player_skin_bindings.find(e.uuid);if(it!=player_skin_bindings.end())input.skin_slot=it->second;
                auto p=session.multiplayer_info().appearances.find(e.uuid);if(p!=session.multiplayer_info().appearances.end())input.hat=p->second.hat;
            }
            auto out=actor_skins.build(input,origin,ActorSkinCatalog::actor_vertex_budget);
            auto lit=e.visual_position;lit.y+=.65*proxy.height;shade(out.mesh,lit);
            if(!out.supported||out.mesh.vertices.empty()||batch.vertices.size()+blend.size()+out.mesh.vertices.size()>remote_budget)continue;
            auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
            batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
            batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;textured_actor_ids.push_back(e.id);custom_textured_count+=input.skin_slot>=0;
        }
        if(external&&local_uuid_known){
            const auto& player=game.player();mc::ActorSkinInput input;
            input.exact_name="minecraft:player";input.position=player.position;input.yaw=input.head_yaw=player.yaw;
            const auto motion=motion_.sample(INT32_MIN,player.position,player.velocity,true,now);
            input.walk_phase=motion.gait;input.ambient_phase=motion.ambient;input.ambient_phase_known=true;input.moving=motion.moving;
            input.default_adult_scale_verified=true;input.scale_multiplier=float(game.player_scale());
            // Local inventory is authoritative for own equipment even when
            // the server does not echo the remote-entity equipment packet to
            // its owning player. Never fabricate slots from display textures.
            EntitySurvival779 local_visual;if(const auto* meta=session.local_survival())local_visual=*meta;
            const auto& inventory=game.player_inventory();
            for(unsigned slot=2;slot<=5;++slot){const unsigned source=10-slot;if(game.player_inventory_slot_known(source)){
                local_visual.equipment[slot]=inventory[source];local_visual.equipment_known|=uint8_t(1u<<slot);
            }}
            if(observed_local_glide(player,0)){local_visual.visual.pose_known=true;local_visual.visual.pose=1;}
            else if(player.swimming||player.crouching){local_visual.visual.pose_known=true;local_visual.visual.pose=player.swimming?3:5;}
            input.survival=&local_visual;input.head_pitch=player.pitch;input.riding=player.riding;input.airborne=!input.riding&&!player.on_ground;
            bind_equipment(input,input.survival,true);
            mc::ItemStack selected;bool projected=false;
            if(game.selected_slot()>=0&&game.selected_slot()<9&&input.main_hand_tile<0&&game.hotbar_item(game.selected_slot(),selected,projected))
                bind_item(selected,input.main_hand_tile,input.main_hand_block,true,!projected);
            if(input.off_hand_tile<0&&game.player_inventory_slot_known(45))bind_item(inventory[45],input.off_hand_tile,input.off_hand_block,true);
            auto it=player_skin_bindings.find(local_uuid);if(it!=player_skin_bindings.end())input.skin_slot=it->second;
            auto p=session.multiplayer_info().appearances.find(local_uuid);if(p!=session.multiplayer_info().appearances.end())input.hat=p->second.hat;
            auto out=actor_skins.build(input,origin,ActorSkinCatalog::actor_vertex_budget);
            auto lit=player.position;lit.y=game.eye_y();shade(out.mesh,lit);
            if(out.supported&&!out.mesh.vertices.empty()&&batch.vertices.size()+blend.size()+out.mesh.vertices.size()<=4096){
                auto split=out.mesh.vertices.begin()+out.mesh.stats.opaque_vertices;
                batch.vertices.insert(batch.vertices.end(),out.mesh.vertices.begin(),split);blend.insert(blend.end(),split,out.mesh.vertices.end());
                batch.stats.quads+=out.mesh.stats.quads;batch.stats.faces+=out.mesh.stats.faces;local_textured=true;
            }
        }
        auto& hand=result.hand;
        if(first_person){
            mc::ActorViewInput input;const auto& player=game.player();
            const auto motion=motion_.sample(INT32_MIN,player.position,player.velocity,true,now);
            input.moving=motion.moving;input.phase=motion.gait;
            const auto* meta=session.local_survival();mc::ActorSkinInput event;bind_equipment(event,meta,true,false);
            input.swing=mining?std::sin(float(now%380)*3.14159265f/380.f):event.attack;
            input.offhand_swing=!mining&&event.offhand_attack;
            input.use_hand=int8_t(game.item_use_hand());
            if(input.use_hand<0)input.use_hand=mc::observed_living_use_hand779(meta);
            if(input.use_hand!=visual_use_hand||now<visual_use_started){visual_use_hand=input.use_hand;visual_use_started=now;}
            input.use_elapsed=float(std::min<uint64_t>(now-visual_use_started,60000))*0.001f;
            input.raise=input.use_hand>=0?std::min(1.f,input.use_elapsed*7.f):0.f;
            auto custom=player_skin_bindings.find(local_uuid);if(custom!=player_skin_bindings.end())input.skin_slot=custom->second;
            mc::ItemStack selected;bool projected=false;const bool main_known=game.selected_slot()>=0&&game.selected_slot()<9&&game.hotbar_item(game.selected_slot(),selected,projected);
            const bool off_known=game.player_inventory_slot_known(45);const auto& off=game.player_inventory()[45];
            if(main_known){
                bind_item(selected,input.tile,input.block,true,!projected);if(input.use_hand==0)input.use_pose=mc::held_use_pose779(selected);
                if(!projected&&bind_observed_map(session,selected,actor_skins,map_background,map_decoration,map_art_context,0,0)){input.map_ready=true;input.map_hand=0;input.map_two_handed=off_known&&off.count==0;}
            }
            if(off_known){
                bind_item(off,input.offhand_tile,input.offhand_block,true);
                if(input.use_hand==1)input.use_pose=mc::held_use_pose779(off);
                if(!input.map_ready&&bind_observed_map(session,off,actor_skins,map_background,map_decoration,map_art_context,0,0)){input.map_ready=true;input.map_hand=1;}
            }
            hand=actor_skins.viewmodel(input);auto lit=player.position;lit.y=game.eye_y();shade(hand.mesh,lit);viewmodel_ready=hand.supported&&!hand.mesh.vertices.empty();
        }
        // A lead is visible only when the server provided an actual holder
        // relation and both endpoint positions are known. Brown ribbon is
        // original procedural art, not a game asset or a gameplay item.
        int rope_tile=-1;auto& leads=result.leads;
        for(const auto* candidate:nearest){
            if(leads>=16||batch.vertices.size()+blend.size()+24>4096)break;
            const auto& e=*candidate;const int32_t holder=session.leash_holder(e.id);if(holder<0)continue;
            const auto* name=visual_type(registry,"minecraft:entity_type",e.type);if(!name)continue;
            const auto a=entity_proxy(name,e);Vec3 from{e.visual_position.x-origin.x,e.visual_position.y-origin.y+.55*a.height,e.visual_position.z-origin.z};
            Vec3 to{};bool known=false;
            const auto& world=session.world_metadata();
            if(world.local_entity_known&&holder==world.local_entity_id){const auto& pos=game.player().position;to={pos.x-origin.x,pos.y-origin.y+1.1,pos.z-origin.z};known=true;}
            else for(const auto& target:game.entities())if(target.id==holder){
                const auto* holder_name=visual_type(registry,"minecraft:entity_type",target.type);if(!holder_name)break;
                const auto proxy=entity_proxy(holder_name,target);to={target.visual_position.x-origin.x,target.visual_position.y-origin.y+.55*proxy.height,target.visual_position.z-origin.z};known=true;break;
            }
            if(!known)continue;
            if(rope_tile<0){
                ModTexturePixels rope{};for(unsigned i=0;i<rope.size();i+=4){const bool strand=((i/4)%16+(i/64))%4<2;rope[i]=strand?123:94;rope[i+1]=strand?86:57;rope[i+2]=strand?43:31;rope[i+3]=255;}
                rope_tile=actor_skins.item_tile(0xfffffffeu,rope,false);
            }
            if(rope_tile<0)break;
            AtlasRect rect;if(!actor_skins.atlas().find(uint32_t(rope_tile),rect))break;
            const auto prior=batch.vertices.size();
            if(append_leash_visual(from,to,rect,batch.vertices,4096-blend.size())){
                const auto quads=(batch.vertices.size()-prior)/6;batch.stats.quads+=quads;batch.stats.faces+=quads;++leads;
            }
        }
        if(textured_actor_ids.empty()&&!local_textured&&!viewmodel_ready&&!leads&&!result.pistons)return result;
        // Transparent actor faces are sorted together (near-first admission is
        // independent of blend order). World depth remains fully authoritative.
        mc::sort_translucent_actor_faces(blend,direction);
        batch.stats.opaque_vertices=batch.vertices.size();batch.vertices.insert(batch.vertices.end(),blend.begin(),blend.end());
    return result;
}
}
