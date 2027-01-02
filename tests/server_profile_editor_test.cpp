#include "server_profile_editor.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(){
    ServerProfiles profiles;ServerProfileEditor editor;TouchKeyboard kb;
    assert(editor.open_new(profiles)&&!editor.ready());
    assert(!editor.commit(profiles,true)&&!editor.set_mapping_assumption(true));
    assert(editor.begin_endpoint(kb));kb.cancel();assert(!editor.accept_endpoint(kb));
    assert(kb.open(KeyboardPurpose::endpoint,"example.invalid:25577"));kb.accept();
    assert(editor.accept_endpoint(kb)&&editor.ready()&&!editor.draft().assume_vanilla_779);
    assert(editor.begin_name(kb)&&kb.replace_text("Home Realm"));kb.accept();assert(editor.accept_name(kb)&&editor.draft().display_name=="Home Realm");
    assert(!editor.set_mapping_assumption(false)&&editor.set_mapping_assumption(true));
    assert(editor.touch(20,32)==ServerEditorAction::edit_endpoint&&editor.touch(20,48)==ServerEditorAction::toggle_mapping);
    assert(editor.touch(20,112)==ServerEditorAction::save&&editor.touch(20,120)==ServerEditorAction::cancel);
    assert(editor.console().find("assumed")!=std::string::npos&&!editor.commit(profiles,false));
    assert(editor.commit(profiles,true)&&!editor.editing()&&profiles.find("server-1")->assume_vanilla_779);
    std::ostringstream stream;assert(profiles.write(stream));ServerProfiles restored;std::istringstream input(stream.str());
    assert(restored.load(input)&&restored.find("server-1")->assume_vanilla_779&&restored.find("server-1")->display_name=="Home Realm");
    assert(editor.open_existing(*restored.find("server-1")));
    assert(kb.open(KeyboardPurpose::endpoint,"other.invalid:25577"));kb.accept();assert(editor.accept_endpoint(kb)&&!editor.draft().assume_vanilla_779);
    editor.clear_name();assert(editor.commit(restored,true)&&!restored.find("server-1")->assume_vanilla_779&&restored.find("server-1")->display_name.empty());
    assert(editor.open_new(restored)&&editor.draft().id=="server-2");editor.cancel();
    auto invalid=ServerProfile{"fixture",ServerEdition::java,ServerPurpose::fixture,{"127.0.0.1",25565},true};
    assert(!restored.upsert(invalid)&&!editor.open_existing(invalid));
    std::istringstream bad("VLP2\nx bedrock normal example.invalid:19132 vanilla779\nEND\n");
    assert(!restored.load(bad));
    std::puts("Owner profile edit, exact selected mapping assumption, endpoint-change reset, fixture/Bedrock refusal PASS");
}
