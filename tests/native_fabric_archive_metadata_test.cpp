#include "native_mod_resource_archive.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){assert(argc==5);NativeModArchiveIdentity id{uint32_t(std::stoul(argv[2])),argv[3],argv[4]};ResourceProgress p;NativeModResourceArchive archive;assert(archive.open(argv[1],true,id,p));NativeFabricMetadata meta;assert(archive.fabric_metadata(meta)&&meta.id=="fabric-api"&&meta.version=="0.116.19+1.21.1"&&meta.nested_jars==49&&meta.nested_jar_paths.size()==49&&std::find(meta.licenses.begin(),meta.licenses.end(),"Apache-2.0")!=meta.licenses.end());assert(meta.requirements.size()==3);for(const char* required:{"fabricloader","java","minecraft"})assert(std::any_of(meta.requirements.begin(),meta.requirements.end(),[&](const auto& r){return !r.negative&&r.id==required&&!r.versions.empty();}));std::vector<uint8_t> untouched{7};for(const auto& path:meta.nested_jar_paths)assert(!archive.read(path,1024,untouched)&&untouched==std::vector<uint8_t>{7});std::cout<<"Actual official Fabric API metadata: fulfilled outer identity, 49 exact declared nested JAR paths present but inert, license/dependency observations PASS\n";}
