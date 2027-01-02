#include "transfer_prompt_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TransferPromptUi ui;Endpoint host;
    assert(parse_endpoint("new.example:25565",host)&&ui.sync(host,13)&&!ui.standard_world);
    ui.input(TransferPromptKey::touch,120,150);assert(ui.standard_world&&ui.choice==TransferPromptChoice::none);
    ui.input(TransferPromptKey::touch,230,222);assert(ui.choice==TransferPromptChoice::approve);
    assert(ui.sync(host,13)&&ui.standard_world&&ui.choice==TransferPromptChoice::approve);
    Endpoint changed;assert(parse_endpoint("other.example:25566",changed)&&ui.sync(changed,13));
    assert(!ui.standard_world&&ui.choice==TransferPromptChoice::none&&ui.destination.host=="other.example");
    ui.input(TransferPromptKey::accept);assert(ui.sync(changed,14)&&ui.choice==TransferPromptChoice::none);
    ui.input(TransferPromptKey::decline);assert(ui.choice==TransferPromptChoice::decline);
    changed.explicit_port=false;assert(!ui.sync(changed,14)&&!ui.visible);
    puts("Transfer review exact destination/generation, explicit choice, no automatic approval PASS");
}
