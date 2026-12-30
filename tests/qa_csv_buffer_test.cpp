#include "qa_csv_buffer.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){mc::QaCsvBuffer<32>b;assert(b.append("%s,%u\n","row",1));assert(b.append("%s,%u\n","row",2));assert(!b.append("%s","123456789012345678901234567890123456789"));assert(b.dropped()==1&&b.rows()==2);auto*f=std::tmpfile();assert(f);auto r=b.flush(f,"name,id\n",128);assert(r.ok&&r.rows==2&&r.dropped==1&&r.bytes==12&&!b.rows());assert(b.append("row,3\n"));r=b.flush(f,"name,id\n",128);assert(r.ok&&r.rows==1);char data[128]={};std::rewind(f);assert(std::fread(data,1,sizeof(data),f)==26);assert(!std::strcmp(data,"name,id\nrow,1\nrow,2\nrow,3\n"));assert(b.append("row,4\n"));r=b.flush(f,"name,id\n",26);assert(!r.ok&&r.rows==1&&!b.rows());std::fclose(f);assert(b.append("row,5\n"));r=b.flush(nullptr,"name,id\n",128);assert(!r.ok&&r.rows==1);std::puts("PASS bounded RAM CSV, explicit dropped rows and failed append receipts");}
