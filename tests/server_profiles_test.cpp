#include "server_profiles.hpp"
#include <cassert>
#include <sstream>
#include <iostream>
using namespace mc;
int main(){
    ServerProfiles p;
    std::istringstream input("VLP1\nlocal_java java fixture 127.0.0.1\nlocal_bedrock bedrock fixture 192.168.1.10\nregular java normal example.invalid:25577\nsecond bedrock normal example.invalid\nEND\n");
    assert(p.load(input)&&p.entries().size()==4);
    assert(p.find("local_java")->endpoint.port==25565&&p.find("local_bedrock")->endpoint.port==19132);
    assert(p.find("regular")->endpoint.port==25577&&p.find("second")->endpoint.port==19132);
    assert(p.find("second")->purpose==ServerPurpose::normal&&!p.find("absent"));
    std::ostringstream stored;assert(p.write(stored));ServerProfiles copy;std::istringstream saved(stored.str());
    assert(copy.load(saved)&&copy.entries().size()==4&&copy.find("local_bedrock")->edition==ServerEdition::bedrock);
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
    std::cout<<"bounded edition-aware profile config roundtrip and refusal PASS (no connection)\n";
}
