#include "qa_bundle.hpp"
#include <cassert>
#include <cstdio>
int main(int argc,char**argv){assert(argc==2);FILE*f=fopen(argv[1],"wb+");assert(f);std::vector<uint32_t> v{10000,20000,30000,40000};auto r=mc::append_qa_bundle(f,42,true,"42,test,3,4,0,100000,20000,40000,40000,40000,25.000,1\n","x,y\n","1,2\n",1,0,"c,d\n","3,4\n",1,0,v,0,1<<20);assert(r.ok&&r.written==4);r=mc::append_qa_bundle(f,43,false,"","x,y\n","5,6\n",1,0,"c,d\n","7,8\n",1,0,{},0,1<<20);assert(r.ok);assert(!mc::append_qa_bundle(f,44,true,"","","",0,0,"","",0,0,{},0,1<<20).ok);fclose(f);puts("bounded one-write trace and telemetry record PASS");}
