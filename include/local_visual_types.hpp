#pragma once
#include "mods.hpp"
namespace mc {
// Factual numeric names from an explicitly locally verified exact Vanilla
// registry report, used only for visual/metadata fallback. No login authority.
class LocalVisualTypes {
public:
    bool load(std::istream&,uint32_t expected_protocol,bool verified_local);
    const char* name(std::string_view registry,uint32_t id)const;
    size_t count()const{return types_.entry_count();}
private: ModRegistry types_;
};
}
