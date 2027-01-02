#include "account_archive_init.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using mc::account::may_initialize_archive;
int main(){
    for(bool recovery:{false,true}){
        assert(may_initialize_archive(0xc8a04554u,true,recovery));
        assert(!may_initialize_archive(0xc8a04554u,false,recovery));
        assert(!may_initialize_archive(0,true,recovery));
        assert(!may_initialize_archive(0xc8a04555u,false,recovery));
        assert(!may_initialize_archive(0xc8a04555u,true,recovery));
        assert(!may_initialize_archive(0xc8a04478u,true,recovery));
    }
    puts("PASS fresh unformatted save initialization; healthy archives and unrelated errors never formatted");
}
