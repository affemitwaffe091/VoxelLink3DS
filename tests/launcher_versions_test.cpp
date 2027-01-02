#include "launcher_versions.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <iterator>
using namespace mc;
int main(int argc,char** argv){
    const std::string manifest=R"({"versions":[{"id":"26.4.1","type":"release","url":"https://piston-meta.mojang.com/v1/packages/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/26.4.1.json","sha1":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","releaseTime":"2026-01-01T00:00:00Z"},{"id":"1.21.11","type":"release","url":"https://piston-meta.mojang.com/v1/packages/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/1.21.11.json","sha1":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","releaseTime":"2025-01-01T00:00:00Z"}]})";
    std::vector<CatalogVersion> catalog;
    assert(parse_version_manifest(manifest,catalog)&&catalog.size()==2);
    assert(catalog[0].playable()&&catalog[0].protocol==779&&!catalog[1].playable());
    assert(find_catalog_version(catalog,"26.4.1")==&catalog[0]);
    auto bad=manifest;bad.replace(bad.find("26.4.1"),6,"../bad");
    assert(!parse_version_manifest(bad,catalog)&&catalog.size()==2);
    bad=manifest;bad.replace(bad.find("piston-meta.mojang.com"),22,"example.invalid");
    assert(!parse_version_manifest(bad,catalog));
    assert(!valid_version_id("../malicious")&&version_install_path("26.4.1")=="sdmc:/voxellink-versions/26.4.1");
    auto legacy=manifest;
    auto first=legacy.find("1.21.11");
    legacy.replace(first,7,"1.14 Pre-Release 1");
    auto second=legacy.find("1.21.11");
    legacy.replace(second,7,"1.14%20Pre-Release%201");
    std::vector<CatalogVersion> old;
    assert(parse_version_manifest(legacy,old)&&!old[1].playable()&&version_install_path(old[1].id).empty());
    auto encoded=legacy;encoded.replace(encoded.find("%20"),3,"%2f");assert(!parse_version_manifest(encoded,old));
    VersionFiles files;assert(!parse_version_metadata("{}",catalog[0],files));
    if(argc==2){
        CatalogVersion actual{"26.4.1","https://piston-meta.mojang.com/v1/packages/9e644161ef390571bf01f72f722d6a428aedbbfd/26.4.1.json","9e644161ef390571bf01f72f722d6a428aedbbfd","",VersionKind::release,779};
        std::ifstream in(argv[1],std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(in)),{});
        assert(parse_version_metadata(bytes,actual,files));
        assert(files.client_size==42629497&&files.index_size==626816&&files.index_id=="36");
        assert(files.client_sha1=="c51ee711a01fe08367403248f57ab6be85b372ac");
        std::cout<<"actual official cached version metadata SHA1/client/index references passed\n";
    }
    std::cout<<"bounded official version catalog and explicit playable gating passed\n";
}
