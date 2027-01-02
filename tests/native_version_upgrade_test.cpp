#include "native_version_assets.hpp"
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){assert(argc==13);for(int i=1;i<13;++i){mc::NativeVersionReport report;std::array<uint8_t,32> digest{},current{};bool latest=false;assert(mc::native_item_source_digest(779,current));assert(mc::validate_native_runtime_version(argv[i],779,report,digest,latest));assert(latest==(i==12));assert((digest==current)==latest);assert(report.fact_tables==unsigned(i==1?20:i>=4?22:21));assert(report.asset_root.find("native-assets-779-v"+std::to_string(5+i))!=std::string::npos);assert(mc::validate_native_version(argv[i],779,report)==latest);printf("v%d runtime receipt verified, current=%u\n",5+i,latest);}}
