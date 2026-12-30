#pragma once
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string_view>
namespace mc {
// Single-owner bounded telemetry scratch. No storage I/O from append().
// A partial/failed write is not blindly retried, because it may duplicate bytes.
struct CsvFlush {size_t rows=0,bytes=0,dropped=0;bool ok=true;};
template<size_t Capacity> class QaCsvBuffer {
public:
 __attribute__((format(printf,2,3))) bool append(const char* fmt,...){
  if(used_>=Capacity){++dropped_;return false;}
  va_list ap;va_start(ap,fmt);const int n=std::vsnprintf(data_.data()+used_,Capacity-used_,fmt,ap);va_end(ap);
  if(n<0||size_t(n)>=Capacity-used_){++dropped_;return false;}
  used_+=size_t(n);++rows_;return true;
 }
 CsvFlush flush(FILE* f,const char* header,size_t file_cap){
  CsvFlush r{rows_,used_,dropped_,true};
  if(used_){
   if(!f||std::fseek(f,0,SEEK_END)!=0)r.ok=false;
   else{const auto n=std::ftell(f);const size_t h=n==0?std::strlen(header):0;
    if(n<0||size_t(n)>file_cap||h>file_cap-size_t(n)||used_>file_cap-size_t(n)-h)r.ok=false;
    else if((h&&std::fwrite(header,1,h,f)!=h)||std::fwrite(data_.data(),1,used_,f)!=used_||std::fflush(f)!=0)r.ok=false;
   }
  }
  used_=rows_=dropped_=0;return r;
 }
 std::string_view view()const{return {data_.data(),used_};}
 void clear(){used_=rows_=dropped_=0;}
 size_t rows()const{return rows_;}size_t bytes()const{return used_;}size_t dropped()const{return dropped_;}
private:std::array<char,Capacity> data_{};size_t used_=0,rows_=0,dropped_=0;
};
}
