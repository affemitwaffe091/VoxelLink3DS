#include "sign_editor_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    SignEditorUi ui;std::array<std::string,4> lines{"Grüße","Original",std::string(384,'x'),""};
    assert(!ui.sync(1,0,0,7,-60,9,true,true,lines));
    assert(ui.sync(1,2,0,7,-60,9,true,true,lines)&&ui.editable&&!ui.changed());
    ui.input(SignEditorKey::down);ui.input(SignEditorKey::edit);
    assert(ui.keyboard.text()=="Original");ui.input(SignEditorKey::left);assert(ui.keyboard.caret()==7);assert(ui.keyboard.touch(16,87));assert(ui.keyboard.text()=="Origina1l");assert(ui.keyboard.replace_text("Neu"));
    ui.input(SignEditorKey::review);assert(ui.draft[1]=="Neu"&&ui.changed()&&ui.choice==SignEditorChoice::none);
    ui.input(SignEditorKey::down);ui.input(SignEditorKey::edit);assert(ui.keyboard.text().size()==384);
    assert(!ui.keyboard.touch(16,87));ui.input(SignEditorKey::cancel);assert(ui.draft[2]==lines[2]);
    ui.input(SignEditorKey::right);assert(ui.offset==24&&!ui.preview(2).empty());
    ui.input(SignEditorKey::review);assert(ui.confirm&&ui.choice==SignEditorChoice::none);
    assert(ui.sync(2,2,1,7,-60,9,false,true,lines)&&!ui.changed()&&!ui.confirm); // stale side/offer
    ui.input(SignEditorKey::clear);ui.input(SignEditorKey::review);assert(ui.confirm);ui.input(SignEditorKey::review);
    assert(ui.choice==SignEditorChoice::submit&&ui.draft[0].empty()&&ui.draft[2]==lines[2]);
    assert(ui.sync(3,2,1,7,-60,9,false,false,lines)&&!ui.editable);ui.input(SignEditorKey::review);assert(ui.choice==SignEditorChoice::none);
    ui.input(SignEditorKey::cancel);assert(ui.choice==SignEditorChoice::cancel);
    puts("Sign line UTF8/full preservation, fresh explicit confirmation, stale offer and read-only safety PASS");
}
