#include "launcher_storage.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){const auto current=launcher_storage(".");assert(current.known&&current.bytes>0);
    assert(!launcher_storage("").known&&storage_allows({},native_catalog_storage_reserve));
    assert(!storage_allows({true,native_catalog_storage_reserve-1},native_catalog_storage_reserve));
    assert(storage_allows({true,native_catalog_storage_reserve},native_catalog_storage_reserve));
    puts("Actual host free bytes queried; bounded storage reserve and unknown state PASS");
}
