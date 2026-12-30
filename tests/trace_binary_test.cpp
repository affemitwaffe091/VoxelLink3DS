#include "trace_binary.hpp"
#include <cassert>
#include <cstdio>
int main(int argc,char**argv){assert(argc==2);FILE*f=fopen(argv[1],"wb+");assert(f);std::vector<uint32_t> a{10000,20000,30000,40000};auto r=mc::append_trace_binary(f,42,"test",a,0,4096);assert(r.ok&&r.written==4&&r.bytes==144);r=mc::append_trace_binary(f,43,"empty",{},0,4096);assert(r.ok&&r.written==0&&r.bytes==128);r=mc::append_trace_binary(f,44,"fail",a,0,272);assert(!r.ok);r=mc::append_trace_binary(f,44,"bad,mode",a,0,4096);assert(!r.ok);assert(fclose(f)==0);std::puts("PASS bounded binary trace writes, empty record and cap rejection");}
