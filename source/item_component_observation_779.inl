// Structural codecs factually audited against matching official 26.4.x
// component registrations. Known-length structured values may be observed
// without retaining/claiming unsupported hashes. No generic length guessing.
struct ItemReadBudget779{unsigned remaining=512;};
WR read_slot(Reader&,ItemStack&,bool template_order=false,bool retain_book_content=true,ItemReadBudget779* budget=nullptr,unsigned depth=0);
bool consume_observed_component779(Reader& r,uint32_t component,ItemReadBudget779& budget,unsigned depth){
    if(r.protocol!=778&&r.protocol!=779)return false; // no unqualified legacy layout assumptions
    uint32_t n=0,v=0;float f=0;double d=0;bool flag=false;std::string value;
    auto key=[&](){return r.string(value,192)&&item_resource_key(value);};
    auto holder_set=[&](){
        uint32_t token;if(!r.positive(token)||token>4097)return false;
        if(!token)return key();
        for(uint32_t i=1;i<token;++i)if(!r.positive(v))return false;
        return true;
    };
    auto sound=[&](){return r.positive(v)&&(v!=0||(key()&&r.boolean(flag)&&(!flag||r.fp(f))));};
    auto optional_sound=[&](){bool exists;return r.boolean(exists)&&(!exists||sound());};
    auto optional_key=[&](){bool exists;return r.boolean(exists)&&(!exists||key());};
    auto effects=[&](){
        uint32_t count;if(!r.positive(count)||count>64)return false;
        for(uint32_t i=0;i<count;++i){
            uint32_t type;if(!r.positive(type)||type>4)return false;
            if(type==0){
                uint32_t size;if(!r.positive(size)||size>64)return false;
                for(uint32_t j=0;j<size;++j)if(!r.registry(RegistryDomain::mob_effect,v)||!skip_mob_effect_details(r,0))return false;
                if(!r.fp(f)||f<0||f>1)return false;
            }else if(type==1){if(!holder_set())return false;}
            else if(type==3){if(!r.fp(f)||f<0||!r.boolean(flag))return false;}
            else if(type==4){if(!sound())return false;}
        }
        return true;
    };
    auto compound=[&](){std::string ignored;return r.p<r.b.size()&&r.b[r.p]==10&&read_chat(r,ignored);};
    auto nested=[&](bool optional){
        bool exists=true;if(optional&&!r.boolean(exists))return false;
        if(!exists)return true;
        auto ignored=std::unique_ptr<ItemStack>(new(std::nothrow) ItemStack{});return ignored&&read_slot(r,*ignored,true,false,&budget,depth+1)==WR::handled;
    };
    auto nested_list=[&](uint32_t limit,bool optional){
        uint32_t count;if(!r.positive(count)||count>limit)return false;
        for(uint32_t i=0;i<count;++i)if(!nested(optional))return false;
        return true;
    };
    auto explosion=[&](){
        uint32_t shape;if(!r.positive(shape)||shape>4)return false;
        for(unsigned list=0;list<2;++list){uint32_t colors;if(!r.positive(colors)||colors>256||!r.skip(size_t(colors)*4))return false;}
        return r.boolean(flag)&&r.boolean(flag);
    };
    switch(component){
    case 5: return r.boolean(flag)&&r.boolean(flag)&&r.fp(f); // UseEffects
    case 7: case 55: return r.fp(f); // minimum_attack_charge, potion_duration_scale
    case 8: return r.positive(v); // DamageType holderRegistry
    case 14: case 15: // AdventureModePredicate list of exact BlockPredicate shapes
        if(!r.positive(n)||n>64)return false;
        for(uint32_t i=0;i<n;++i){
            if(!r.boolean(flag)||(flag&&!holder_set())||!r.boolean(flag))return false;
            if(flag){
                uint32_t properties;if(!r.positive(properties)||properties>64)return false;
                for(uint32_t j=0;j<properties;++j){
                    if(!r.string(value,256)||!r.boolean(flag))return false;
                    if(flag){if(!r.string(value,256))return false;}
                    else for(unsigned bound=0;bound<2;++bound)if(!r.boolean(flag)||(flag&&!r.string(value,256)))return false;
                }
            }
            if(!r.boolean(flag)||(flag&&!compound()))return false;
            // Exact and partial typed matchers are both lists; nonempty
            // predicates require their own codecs, not assumed zero lengths.
            uint32_t exact,partial;if(!r.positive(exact)||exact||!r.positive(partial)||partial)return false;
        }
        return true;
    case 16: // ItemAttributeModifiers: actual entry list, typed display
        if(!r.positive(n)||n>128)return false;
        for(uint32_t i=0;i<n;++i){
            uint32_t attribute,operation,slot,display;
            if(!r.registry(RegistryDomain::attribute,attribute)||!key()||!r.dp(d)||!r.positive(operation)||operation>2||
               !r.positive(slot)||slot>10||!r.positive(display)||display>2)return false;
            if(display==2&&!read_chat(r,value))return false; // inert override component
        }
        return true;
    // Official DataComponentType.Builder fallback is
    // fromCodecWithRegistries -> tagCodec; length is derived from bounded NBT.
    case 22:case 45:case 50:case 60:case 69:case 82:case 83:
        return read_chat(r,value);
    case 23: return r.positive(v)&&r.fp(f)&&r.boolean(flag); // FoodProperties
    case 24: return r.fp(f)&&f>=0&&r.positive(v)&&v<=11&&optional_sound()&&r.boolean(flag)&&effects();
    case 25: return nested(false); // UseRemainder ItemStackTemplate
    case 27: case 33: case 68: return holder_set(); // damage resistant, repairable, banner pattern set
    case 28: // Tool rules: holder set, optional speed, optional correctness
        if(!r.positive(n)||n>128)return false;
        for(uint32_t i=0;i<n;++i){
            if(!holder_set()||!r.boolean(flag)||(flag&&!r.fp(f))||!r.boolean(flag)||(flag&&!r.boolean(flag)))return false;
        }
        return r.fp(f)&&r.positive(v)&&r.boolean(flag);
    case 29: return r.positive(v)&&r.fp(f); // Weapon
    case 30: // AttackRange six finite floats
        for(unsigned i=0;i<6;++i)if(!r.fp(f))return false;
        return true;
    case 31: case 42: case 44: case 66: return r.positive(v); // bounded scalar properties
    case 32: // equippable: slot, optional sound/asset/overlay/allowed entities, five flags, optional sound
        if(!r.positive(v)||v>7||!optional_sound()||!optional_key()||!optional_key()||!r.boolean(flag)||(flag&&!holder_set()))return false;
        for(unsigned i=0;i<5;++i)if(!r.boolean(flag))return false;
        return optional_sound();
    case 36:return effects(); // death protection
    case 34: case 121: return true; // explicit Unit.STREAM_CODEC glider/waxed
    case 40: case 41: return r.positive(v)&&r.positive(v); // SwingAnimation enum + duration
    case 47: case 92: case 97: case 98: case 115: case 116: case 117: case 122:
        return r.positive(v)&&v<=15; // DyeColor exact enum
    case 52: return nested_list(256,false); // charged projectiles, local bounded subset of official1024
    case 53: return nested_list(256,false); // bundle contents
    case 56: // suspicious stew effects: actual registry effect, duration
        if(!r.positive(n)||n>64)return false;
        for(uint32_t i=0;i<n;++i)if(!r.registry(RegistryDomain::mob_effect,v)||!r.positive(v))return false;
        return true;
    case 61: return r.registry(RegistryDomain::entity_type,v)&&compound(); // typed entity data
    case 62: return compound(); // bucket data
    case 63: return r.registry(RegistryDomain::block_entity_type,v)&&compound(); // typed block entity data
    case 64: case 65: case 67: return r.positive(v)&&v!=0; // registered TrimMaterial holder; inline codec unsupported

    case 71: return explosion();
    case 72: // fireworks: flight duration and explosion list
        if(!r.positive(v)||v>255||!r.positive(n)||n>64)return false;
        for(uint32_t i=0;i<n;++i)if(!explosion())return false;
        return true;
    case 74: return key(); // note block sound resource identifier
    case 77: // decorated pot sides: four optional templates
        for(unsigned i=0;i<4;++i)if(!nested(true))return false;
        return true;
    case 78: return nested_list(256,true); // container contents optional templates
    case 79: // actual block state property string map
        if(!r.positive(n)||n>128)return false;
        for(uint32_t i=0;i<n;++i)if(!r.string(value,256)||!r.string(value,256))return false;
        return true;
    case 80: // Bees: observed list of registry entity type and two tick counts
        if(!r.positive(n)||n>64)return false;
        for(uint32_t i=0;i<n;++i)if(!r.registry(RegistryDomain::entity_type,v)||!r.positive(v)||!r.positive(v))return false;
        return true;
    case 81: return nested(false); // sulfur cube content
    case 84: // SoundEvent holder; nonzero registry ordinal+1 or inline direct codec
        return sound();
    case 88:return holder_set()&&r.fp(f); // visibility multiplier
    case 118:return r.positive(v); // decorated pot pattern holderRegistry
    case 119:case 120: // fixed four raw and optional fixed four filtered SignText
        for(unsigned i=0;i<4;++i)if(!read_chat(r,value))return false;
        if(!r.boolean(flag))return false;
        if(flag)for(unsigned i=0;i<4;++i)if(!read_chat(r,value))return false;
        return r.positive(v)&&v<=15&&r.boolean(flag);
    case 89:case 90:case 91:case 93:case 94:case 95:case 96:case 99:case 100:
    case 101:case 102:case 103:case 104:case 105:case 106:case 107:case 108:case 109:
    case 111:case 112:case 113:case 114:
        return r.positive(v); // exact direct variant holder/enum shape
    case 110: return r.positive(v)&&v!=0; // PaintingVariant registered holder; inline unsupported
    default:return false;
    }
}
