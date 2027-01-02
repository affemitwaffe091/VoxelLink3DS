#include "inventory_layout.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool overlap(const SlotRect& a,const SlotRect& b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
int main(){for(unsigned columns=0;columns<=5;++columns){const int total=38+int(columns)*3;for(int slot=0;slot<total;++slot){auto r=mount_slot_rect(slot,total,columns,1);assert(r.w&&r.h&&r.x>=0&&r.y>=0&&r.x+r.w<=320&&r.y+r.h<=202&&r.contains(r.x+r.w/2,r.y+r.h/2));for(int other=0;other<slot;++other)assert(!overlap(r,mount_slot_rect(other,total,columns,1)));}assert(mount_slot_rect(total-1,total,columns,1).x==player_slot_rect(44).x);}
 assert(mount_slot_rect(0,38,0,2).w&&mount_slot_rect(37,38,0,2).w&&!mount_slot_rect(0,41,1,2).w&&!mount_slot_rect(0,53,4,1).w&&!mount_slot_rect(-1,38,0,1).w);
 puts("Exact mount gear/storage/player geometry for all column counts, Nautilus, and invalid shapes PASS");}
