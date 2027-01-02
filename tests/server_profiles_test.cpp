#include "server_profiles.hpp"
#include <cassert>
#include <sstream>
#include <iostream>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    ServerProfiles p;
    std::istringstream input("VLP1\nlocal_java java fixture 127.0.0.1\nlocal_bedrock bedrock fixture 192.168.1.10\nregular java normal example.invalid:25577\nsecond bedrock normal example.invalid\nEND\n");
    assert(p.load(input)&&p.entries().size()==4);
    assert(p.find("local_java")->endpoint.port==25565&&p.find("local_bedrock")->endpoint.port==19132);
    assert(p.find("regular")->endpoint.port==25577&&p.find("second")->endpoint.port==19132);
    assert(p.find("second")->purpose==ServerPurpose::normal&&!p.find("absent"));
    std::ostringstream stored;assert(p.write(stored));ServerProfiles copy;std::istringstream saved(stored.str());
    assert(copy.load(saved)&&copy.entries().size()==4&&copy.find("local_bedrock")->edition==ServerEdition::bedrock);
    assert(!copy.find("local_java")->endpoint.explicit_port&&copy.find("regular")->endpoint.explicit_port);
    ServerProfile srv{"srv",ServerEdition::java,ServerPurpose::normal,{"game.example",25565,false}};
    srv.display_name="My server #1";
    assert(copy.upsert(srv)&&!copy.find("srv")->endpoint.explicit_port);
    std::ostringstream alias;assert(copy.write(alias));ServerProfiles copy3;std::istringstream named(alias.str());
    assert(copy3.load(named)&&server_display_name(*copy3.find("srv"))=="My server #1"&&!copy3.find("srv")->endpoint.explicit_port);
    srv.display_name=" Bad";assert(!copy3.upsert(srv));
    std::istringstream encoded_bad("VLP3\nx java normal example.invalid unknown 000a\nEND\n");assert(!copy3.load(encoded_bad));
    for(const auto* raw:{"VLP1\na java fixture example.invalid\nEND\n",
                         "VLP1\na java fixture 8.8.8.8\nEND\n",
                         "VLP1\na java fixture 192.168.01.1\nEND\n",
                         "VLP1\na bedrock normal example.invalid:0\nEND\n",
                         "VLP1\na bedrock normal example.invalid:99999\nEND\n",
                         "VLP1\na bedrock bypass 127.0.0.1\nEND\n",
                         "VLP1\na java normal https://example.invalid\nEND\n",
                         "VLP1\na java normal user@example.invalid\nEND\n",
                         "VLP1\na java normal example.invalid password\nEND\n",
                         "VLP1\na java fixture 127.0.0.1\na bedrock normal example.invalid\nEND\n",
                         "VLP1\nEND\ntrailing\n","VLP1\nEND"}){
        std::istringstream bad(raw);assert(!p.load(bad)&&p.entries().size()==4);
    }
    std::string excess="VLP1\n";
    for(unsigned i=0;i<33;++i)excess+="s"+std::to_string(i)+" java fixture 127.0.0.1\n";
    excess+="END\n";std::istringstream big(excess);assert(!p.load(big));
    std::istringstream longline("VLP1\n"+std::string(321,'a')+"\nEND\n");assert(!p.load(longline));
    ServerProfile recent{"recent",ServerEdition::java,ServerPurpose::fixture,{"127.0.0.1",25565}};
    assert(p.upsert(recent)&&p.entries().size()==5);
    recent.endpoint.port=25566;assert(p.upsert(recent)&&p.find("recent")->endpoint.port==25566&&p.entries().size()==5);
    recent.endpoint.host="example.invalid";assert(!p.upsert(recent)&&p.find("recent")->endpoint.host=="127.0.0.1");
    if(argc==2){std::string path=argv[1];assert(p.save_local(path));ServerProfiles actual;bool missing=false;assert(actual.load_local(path,missing)&&!missing&&actual.find("recent")->endpoint.port==25566);
        recent.endpoint={"127.0.0.1",25567};assert(p.upsert(recent)&&p.save_local(path));
        assert(actual.load_local(path,missing)&&actual.find("recent")->endpoint.port==25567);
        {std::ofstream torn(path+".a",std::ios::trunc);torn<<"VLPJ1 3\nVLP2\n";}
        recent.endpoint.port=25568;assert(p.upsert(recent)&&!p.save_local(path));
        assert(actual.load_local(path,missing)&&actual.find("recent")->endpoint.port==25567);
        std::remove((path+".a").c_str());std::remove((path+".b").c_str());
        {std::ofstream original(path);original<<"VLP1\nold java normal example.invalid\nEND\n";}
        assert(actual.load_local(path,missing)&&actual.find("old")&&!actual.find("old")->assume_vanilla_779);
        assert(p.save_local(path)&&actual.load_local(path,missing)&&actual.find("recent")->endpoint.port==25568);
        {std::ifstream original(path);std::string header;std::getline(original,header);assert(header=="VLP1");}
        assert(p.erase("recent")&&!p.erase("recent")&&p.save_local(path));
        assert(actual.load_local(path,missing)&&!actual.find("recent")&&actual.find("regular"));
        std::remove((path+".b").c_str());
        std::remove(path.c_str());std::remove((path+".a").c_str());
    }
    std::cout<<"bounded edition-aware profile config roundtrip and refusal PASS (no connection)\n";
}
