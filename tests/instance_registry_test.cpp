#include "instance_registry.hpp"
#include <cassert>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==2);using namespace mc;const std::string root=argv[1];
    InstanceRegistry r(root);assert(r.load(default_instance_names(),0));assert(r.active()==0&&r.entries()[0].present&&!r.entries()[1].present);
    assert(r.create(1,"Survival"));assert(r.select(1));assert(r.entries()[1].generation>0);
    const auto old=r.settings_path(1);
    {std::ofstream out(old);out<<"neutral config";}
    {std::ofstream out(r.sandbox_path(1)+".a");out<<"local sandbox";}
    std::filesystem::create_directories(r.packages_path(1)+"/.voxellink-disabled");
    {std::ofstream out(r.packages_path(1)+"/nice.zip");out<<"neutral archive";}
    {std::ofstream out(r.packages_path(1)+"/.voxellink-disabled/nice.zip");out<<"VPD1\n";}
    {std::ofstream out(r.packages_path(1)+"/native.lua");out<<"local script";}
    std::filesystem::create_directories(r.packages_path(1)+"/derived-visuals");
    {std::ofstream out(r.packages_path(1)+"/derived-visuals/cache");out<<"derived local data";}

    assert(r.duplicate(1,2,"Creative"));assert(r.settings_path(2)!=old);
    {std::ifstream in(r.settings_path(2));std::string s;getline(in,s);assert(s=="neutral config");}
    assert(std::filesystem::exists(r.sandbox_path(2)+".a"));
    assert(std::filesystem::exists(r.packages_path(2)+"/.voxellink-disabled/nice.zip"));
    assert(std::filesystem::exists(r.packages_path(2)+"/native.lua"));
    assert(!std::filesystem::exists(r.packages_path(2)+"/derived-visuals"));
    std::string key;
    assert(r.export_instance(1,root+"/exports",key));
    const auto exports=r.list_exports(root+"/exports");assert(exports.size()==1&&exports[0].name=="Survival"&&exports[0].digest_manifest);
    assert(!std::filesystem::exists(root+"/exports/"+key+"/packages/native.lua"));
    assert(!std::filesystem::exists(root+"/exports/"+key+"/packages/derived-visuals"));
    const auto exported_settings=root+"/exports/"+key+"/settings.vls";
    // A same-length corruption is not detectable from directory size;
    // import now verifies exact SHA256 before committing an instance.
    {std::ofstream out(exported_settings);out<<"damaged config";}
    assert(!r.import_instance(3,root+"/exports",key,"Corrupt",true));
    assert(!r.entries()[3].present);
    {std::ofstream out(exported_settings);out<<"neutral config";}
    const auto unexpected=root+"/exports/"+key+"/unexpected.txt";
    {std::ofstream out(unexpected);out<<"extra";}
    assert(!r.import_instance(3,root+"/exports",key,"Extra",true));
    std::filesystem::remove(unexpected);
    assert(r.import_instance(3,root+"/exports",key,"Imported",true));
    assert(std::filesystem::exists(r.sandbox_path(3)+".a")&&!std::filesystem::exists(r.packages_path(3)+"/native.lua"));
    const auto retired_projection=r.packages_path(2)+"/derived-visuals";
    std::vector<std::string> parents;
    assert(r.catalog_projection_parents(parents)&&std::find(parents.begin(),parents.end(),retired_projection)!=parents.end());
    assert(r.storage_bytes(2)>0);assert(!r.retire(1,true));assert(!r.retire(2,false));assert(r.retire(2,true));
    const auto generation=r.entries()[2].generation;
    assert(r.create(2,"New creative")&&r.entries()[2].generation!=generation);
    assert(r.catalog_projection_parents(parents)&&std::find(parents.begin(),parents.end(),retired_projection)!=parents.end());
    auto retired=r.retired_storage();assert(retired.count==1&&retired.bytes>0);
    assert(!r.purge_retired(false));assert(r.purge_retired(true));assert(!r.retired_storage().count);
    assert(r.catalog_projection_parents(parents)&&std::find(parents.begin(),parents.end(),retired_projection)==parents.end());
    std::filesystem::create_directory(root+"/i2-999");
    assert(!r.catalog_projection_parents(parents)); // ambiguous generation: retain all bases
    std::filesystem::remove(root+"/i2-999");
    assert(!std::filesystem::exists(r.packages_path(2)));
    std::filesystem::create_directory_symlink(r.packages_path(1),r.packages_path(2));
    assert(!r.catalog_projection_parents(parents)); // no traversal through archive-root aliases
    std::filesystem::remove(r.packages_path(2));
    assert(std::filesystem::exists(old));
    assert(!std::filesystem::exists(r.settings_path(2))&&!std::filesystem::exists(r.sandbox_path(2)+".a"));assert(!r.set_version(2,"1.21.11"));
    assert(r.rename(1,"My survival"));
    InstanceRegistry next(root);assert(next.load(default_instance_names(),0));assert(next.active()==1&&next.entries()[1].name=="My survival");
    std::cout<<"instance create, duplicate configuration, select, retire/recreate isolated generation and recovery passed\n";
}
