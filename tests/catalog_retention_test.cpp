#include "catalog_retention.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);const std::string root=argv[1],parent=root+"/derived",base(64,'a'),stack(64,'b'),dir=parent+"/pack-"+stack;
    std::set<std::string> hashes;
    assert(collect_layer_base_receipts({parent},hashes)&&hashes.empty());
    std::filesystem::create_directories(dir);
    {std::ofstream f(dir+"/receipt.txt");f<<"VLAYER9 779 "<<base<<" "<<stack<<"\nEND\n";}
    assert(collect_layer_base_receipts({parent},hashes)&&hashes==std::set<std::string>{base});
    {std::ofstream f(dir+"/receipt.txt");f<<"VLAYER10 779 "<<base<<" "<<stack<<"\nEND\n";}
    assert(collect_layer_base_receipts({parent},hashes)&&hashes.count(base));
    std::filesystem::create_directories(parent+"/pack-"+std::string(64,'c')+".part");
    assert(collect_layer_base_receipts({parent},hashes)&&hashes.size()==1);
    {std::ofstream f(dir+"/receipt.txt");f<<"VLAYER9 779 "<<base<<" "<<std::string(64,'d')<<"\n";}
    assert(!collect_layer_base_receipts({parent},hashes)&&hashes.count(base)); // no partial replacement on uncertain scan
    {std::ofstream f(dir+"/receipt.txt");f<<"VLAYER9 779 "<<base<<" "<<stack<<"\n";}
    std::filesystem::remove(dir+"/receipt.txt");
    assert(!collect_layer_base_receipts({parent},hashes)); // a published but incomplete root is uncertain
    {std::ofstream f(dir+"/receipt.txt");f<<"VLAYER9 779 "<<base<<" "<<stack<<"\n";}
    std::filesystem::create_symlink(dir,parent+"/pack-"+std::string(64,'e'));
    assert(!collect_layer_base_receipts({parent},hashes));
    puts("PASS retain prior exact pack base receipt, latest multi-digit schema, stale staging ignored and ambiguous/symlink refusal");
}
