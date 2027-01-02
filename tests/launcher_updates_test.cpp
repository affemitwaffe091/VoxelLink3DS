#include "launcher_updates.hpp"
#include <cassert>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <unistd.h>
using namespace mc;
int main(int argc,char** argv){
    std::string json=R"({"draft":false,"prerelease":false,"tag_name":"v76","assets":[{"name":"VoxelLink3DS.cia","state":"uploaded","size":2000000,"digest":"sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","browser_download_url":"https://github.com/affemitwaffe091/VoxelLink3DS/releases/download/v76/VoxelLink3DS.cia"}]})";
    AppUpdateRelease r;assert(parse_app_update_release(json,r)&&r.revision==76&&r.newer(75)&&!r.newer(76));
    auto bad=json;bad.replace(bad.find("affemitwaffe091"),15,"another-repo");assert(!parse_app_update_release(bad,r));
    bad=json;bad.replace(bad.find("false"),5,"true");assert(!parse_app_update_release(bad,r));
    bad=json;bad.replace(bad.find("sha256:"),7,"sha1:");assert(!parse_app_update_release(bad,r));
    assert(!verify_app_update_package("/nonexistent",r));
    if(argc==4){
        uint32_t revision=uint32_t(std::stoul(argv[3]));
        auto tag="v"+std::to_string(revision);
        AppUpdateRelease actual{tag,"VoxelLink3DS.cia","https://github.com/affemitwaffe091/VoxelLink3DS/releases/download/"+tag+"/VoxelLink3DS.cia",argv[2],revision,uint32_t(std::filesystem::file_size(argv[1]))};
        assert(verify_app_update_package(argv[1],actual));
        char tmp[]="/tmp/voxellink-update-history-XXXXXX";assert(mkdtemp(tmp));
        std::string path=std::string(tmp)+"/"+tag+"-VoxelLink3DS.cia";
        std::filesystem::copy_file(argv[1],path);
        assert(record_staged_app_update(tmp,actual)&&record_staged_app_update(tmp,actual));
        auto history=list_staged_app_updates(tmp);assert(history.size()==1&&history[0].release.revision==revision&&history[0].package_path==path);
        std::filesystem::rename(path+".vua",path+".vua.part");
        assert(record_staged_app_update(tmp,actual)&&list_staged_app_updates(tmp).size()==1);
        std::filesystem::remove(path+".vua");{std::ofstream torn(path+".vua.part");torn<<"incomplete";}
        assert(record_staged_app_update(tmp,actual)&&std::filesystem::exists(path+".vua.part.retained-1"));
        {std::fstream changed(path,std::ios::in|std::ios::out|std::ios::binary);changed.seekp(64);changed.put('x');}
        assert(list_staged_app_updates(tmp).empty());
        std::filesystem::remove_all(tmp);

        actual.revision=revision+1;actual.tag="v"+std::to_string(actual.revision);actual.url="https://github.com/affemitwaffe091/VoxelLink3DS/releases/download/"+actual.tag+"/VoxelLink3DS.cia";
        assert(!verify_app_update_package(argv[1],actual));
        std::cout<<"actual local ordinary CIA digest, title, remaster and 178MiB metadata passed\n";
    }
    std::cout<<"bounded official release source, digest, stability and revision gating passed\n";
}
