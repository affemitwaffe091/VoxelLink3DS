#include "native_item_projection.hpp"
#include "item_icons.hpp"
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    assert(argc==2);
    mc::ResourceProgress progress;
    std::vector<uint8_t> result;
    mc::NativeIconProjectionReport report;
    assert(!mc::project_native_item_icons(argv[1],777,progress,result,report)&&result.empty());
    assert(mc::project_native_item_icons(argv[1],779,progress,result,report));
    std::array<uint8_t,32> source{};assert(mc::native_item_source_digest(779,source));
    mc::ItemIcons icons;assert(icons.load(result.data(),result.size(),779,source));
    assert(icons.count()==report.flat+report.swatch);
    assert(report.flat>100&&report.swatch>100&&report.unsupported>0&&report.composed>0&&report.model_proxy>0);
    printf("Native item projection: %u flat/composited, %u swatch/model proxies, %u explicit unsupported, %u unique PNG, %zu bytes\n",report.flat,report.swatch,report.unsupported,report.unique_images,result.size());
    unsigned count=0;for(unsigned i=1;i<2000;++i){mc::ModTexturePixels pix{};mc::ItemIconKind kind{};if(icons.lookup(i,pix,kind))++count;}
    assert(count==icons.count());
    progress.cancel.store(true);assert(!mc::project_native_item_icons(argv[1],779,progress,result,report)&&!result.empty());
    printf("Additional composited flat %u, approximate model %u, idle variants %u, exact direct mappings %u\n",report.composed,report.model_proxy,report.idle_variant,report.pack_mapped);
    puts("Projector and production icon decoder agree; cancellation preserves installed output");
}
