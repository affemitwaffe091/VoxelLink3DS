#include "multiplayer_panel.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){MultiplayerInfo779 data;data.revision=7;data.tab_header="Server welcome";data.tab_footer="Footer";for(int n=0;n<10;++n){PlayerUuid779 id{};id[0]=uint8_t(n);auto& p=data.players[id];p.name="Player"+std::to_string(n);p.list_order=n;p.latency=50+n;p.listed=n!=9;p.chat_key={1,2,3};}size_t offset=0;auto decorate=[](std::string_view s){return "Team "+std::string(s);};
 auto view=multiplayer_panel(data,0,offset,"",decorate);assert(view.total==9&&view.rows.size()==7&&view.rows[0].label=="Team Player8"&&view.rows[0].value=="58 ms"&&view.header=="Server welcome");offset=500;view=multiplayer_panel(data,0,offset,"",decorate);assert(offset==2&&view.rows.size()==7);
 auto& objective=data.objectives["board"];objective.title="Scores";objective.scores["#hidden"]={100,"",{}};objective.scores["first"]={20,"Custom",{3,"Gold"}};objective.scores["second"]={10,"",{1,{}}};objective.scores["third"]={-2,"",{}};offset=0;
 view=multiplayer_panel(data,1,offset,"board",decorate);assert(view.total==3&&view.rows[0].label=="Custom"&&view.rows[0].value=="Gold"&&view.rows[1].value.empty()&&view.rows[2].value=="-2");assert(multiplayer_panel(data,1,offset,"other",decorate).rows.empty());
 PlayerUuid779 id{};data.bosses[id]={"Boss",.45f,3,2,0};view=multiplayer_panel(data,2,offset,"",decorate);assert(view.rows.size()==1&&view.rows[0].value=="45%"&&view.rows[0].style==2&&view.rows[0].color==3);
 puts("Graphical multiplayer panel visible sorted listed players, exact score formats/team text and actual boss values PASS");}
