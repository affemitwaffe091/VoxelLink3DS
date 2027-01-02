#include "conduct_review_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
bool render(char32_t cp){return (cp>=32&&cp<=126)||cp==U'ü';}
int main(){
    std::string full;for(unsigned i=0;i<45;++i)full+="Rule "+std::to_string(i)+"\n";
    ConductReviewUi ui;assert(ui.sync(1,9,full,render)&&ui.page_count()==3&&!ui.can_review());
    ui.input(ConductReviewKey::review);assert(!ui.confirm&&ui.choice==ConductChoice::none);
    ui.input(ConductReviewKey::next);assert(!ui.can_review());
    ui.input(ConductReviewKey::next);assert(ui.can_review()&&ui.reviewed_page==2);
    ui.input(ConductReviewKey::review);assert(ui.confirm&&ui.choice==ConductChoice::none);
    assert(ui.sync(2,9,"Neue Regeln: grüß",render)&&!ui.displayable&&!ui.confirm); // unsupported ß
    ui.input(ConductReviewKey::review);assert(ui.choice==ConductChoice::none);
    ui.input(ConductReviewKey::decline);assert(ui.choice==ConductChoice::decline);
    assert(ui.sync(3,10,"Neue Regeln: Gruß\n",+[](char32_t cp){return (cp>=32&&cp<=126)||cp==U'ß';})&&ui.can_review());
    ui.input(ConductReviewKey::review);ui.input(ConductReviewKey::review);assert(ui.choice==ConductChoice::accept);
    assert(ui.sync(4,10,std::string(8193,'\n'),render)&&!ui.displayable&&ui.lines.empty()&&!ui.can_review());
    puts("Complete bounded server rules review, sequential pages, explicit fresh confirmation, unsupported safe refusal PASS");
}
