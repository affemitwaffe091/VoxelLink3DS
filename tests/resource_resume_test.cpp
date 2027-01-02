#define VOXELLINK_RESOURCE_CURL
#include "../source/resource_download.cpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);
    std::string root=argv[1], part=root+"/verified.part", path=root+"/verified";
    ResourceArtifact artifact{"verified","https://example.invalid/artifact","a9993e364706816aba3e25717850c26c9cd0d89d",3};
    ResourceProgress p;
    FILE* f=tmpfile(); assert(f);
    Sink sink(f,p,3,7);sink.ranged=true;sink.resume=1;sink.written=1;
    auto header=[&](std::string h){return range_header(h.data(),1,h.size(),&sink);};
    char bc[]="bc";
    assert(accept(bc,1,2,&sink)==0);
    header("Content-Range: bytes 0-2/3\r\n");assert(!sink.range_valid);
    header("Content-Range: bytes 1-2/4\r\n");assert(!sink.range_valid);
    header("Content-Range: bytes 1-1/3\r\n");assert(!sink.range_valid);
    header("Content-Range: bytes 1-2/3\r\n");assert(sink.range_valid);
    header("HTTP/1.1 200 OK\r\n");assert(!sink.range_valid);
    header("Content-Range: bytes 1-2/3\r\n");assert(sink.range_valid);
    assert(sink.hash.start());assert(accept(bc,1,2,&sink)==2);assert(p.bytes.load()==10);
    fclose(f);
    assert(valid_artifact(artifact)); auto traversal=artifact;traversal.name="../bad";assert(!valid_artifact(traversal));
    traversal.name="mods/fabric-api-0.123+1.21.jar";assert(valid_artifact(traversal));
    traversal.name="resourcepacks/My safe pack.zip";assert(valid_artifact(traversal));
    traversal.name="mods/../bad.jar";assert(!valid_artifact(traversal));
    traversal.name="unknown/bad.jar";assert(!valid_artifact(traversal));
    {std::ofstream o(part,std::ios::binary);o<<"abc";}
    p.cancel=true;assert(install_part(path,part,artifact,p)==ResourceError::network);
    p.cancel=false; assert(install_part(path,part,artifact,p)==ResourceError::none);
    assert(verify_resource_file(path,artifact));assert(!std::filesystem::exists(part));
    {std::ofstream o(part,std::ios::binary);o<<"abc";}
    assert(install_part(path,part,artifact,p)==ResourceError::filesystem);
    std::filesystem::remove(part);std::filesystem::remove(path);
    // Exact retained generations never overwrite earlier corrupt data.
    for(unsigned i=0;i<9;++i){
        {std::ofstream o(path,std::ios::binary);o<<i;}
        assert(retain_invalid(path)&&!std::filesystem::exists(path));
        const auto retained=path+".invalid"+(i?"-"+std::to_string(i):std::string{});
        std::ifstream in(retained);unsigned value=99;in>>value;assert(value==i);
    }
    {std::ofstream o(path,std::ios::binary);o<<"last";}
    assert(!retain_invalid(path)&&std::filesystem::exists(path));
    std::filesystem::remove(path);
    std::filesystem::create_symlink(root+"/does-not-exist",path);
    assert(!retain_invalid(path)&&std::filesystem::is_symlink(path));
    std::filesystem::remove(path);
    // A verified complete part may still publish on explicit repair, without
    // contacting the neutral invalid endpoint.
    {std::ofstream o(part,std::ios::binary);o<<"abc";}
    p.repair_invalid=true;assert(acquire(artifact,root,"",p,0)==ResourceError::none);
    assert(verify_resource_file(path,artifact)&&!std::filesystem::exists(part));
    std::cout<<"bounded range parser, cancellation, hash and atomic install checks passed\n";
}
