#include "mod_texture.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <zlib.h>

namespace mc {
namespace {
constexpr unsigned width=16, height=16;
constexpr size_t raw_max=128*(1+128*4);
constexpr unsigned max_chunks=128;
struct alignas(std::max_align_t) InflateHeader { size_t charge; };
struct MemoryBudget { size_t used=0; };
voidpf bounded_alloc(voidpf ctx,uInt count,uInt size) {
    auto& budget=*static_cast<MemoryBudget*>(ctx);
    if(!count||!size||size>(mod_png16_work_budget-sizeof(InflateHeader))/count)
        return nullptr;
    size_t charge=size_t(count)*size+sizeof(InflateHeader);
    if(charge>mod_png16_work_budget-budget.used)return nullptr;
    auto* allocation=std::calloc(1,charge);
    if(!allocation)return nullptr;
    auto* h=new(allocation) InflateHeader{charge};
    budget.used+=charge;
    return h+1;
}
void bounded_free(voidpf ctx,voidpf mem) {
    if(!mem)return;
    auto& budget=*static_cast<MemoryBudget*>(ctx);
    auto* h=static_cast<InflateHeader*>(mem)-1;
    budget.used-=h->charge;
    std::free(h);
}
struct Inflate {
    MemoryBudget budget;
    z_stream z{};
    bool initialized=false, finished=false;
    Inflate()=default;
    Inflate(const Inflate&)=delete;
    Inflate& operator=(const Inflate&)=delete;
    ~Inflate(){if(initialized)inflateEnd(&z);}
    bool begin(uint8_t* output,size_t cap) {
        z.zalloc=bounded_alloc;
        z.zfree=bounded_free;
        z.opaque=&budget;
        initialized=inflateInit(&z)==Z_OK;
        if(!initialized)return false;
        z.next_out=output;
        z.avail_out=static_cast<uInt>(cap);
        return true;
    }
    bool feed(const uint8_t* data,size_t n,size_t expected) {
        if(!n)return true;
        if(!initialized||finished)return false;
        z.next_in=const_cast<uint8_t*>(data);
        z.avail_in=static_cast<uInt>(n);
        while(z.avail_in) {
            auto old_in=z.avail_in,old_out=z.avail_out;
            auto status=inflate(&z,Z_NO_FLUSH);
            if(z.total_out>expected||!z.avail_out)return false;
            if(status==Z_STREAM_END) {
                finished=true;
                return z.avail_in==0;
            }
            if(status!=Z_OK||(z.avail_in==old_in&&z.avail_out==old_out))return false;
        }
        return true;
    }
    bool finish(size_t expected) {
        if(!initialized)return false;
        if(!finished) {
            z.next_in=Z_NULL;
            z.avail_in=0;
            if(inflate(&z,Z_FINISH)!=Z_STREAM_END)return false;
            finished=true;
        }
        return z.total_out==expected;
    }
};
uint16_t be16(const uint8_t* p) { return uint16_t(uint16_t(p[0])<<8|uint16_t(p[1])); }
uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];
}
bool named(const uint8_t* type,const char* name) {return std::memcmp(type,name,4)==0;}
bool valid_tag(const uint8_t* type) {
    for(unsigned i=0;i<4;i++)if(!((type[i]>='A'&&type[i]<='Z')||(type[i]>='a'&&type[i]<='z')))return false;
    return (type[2]&0x20u)==0; // reserved bit
}
struct Info {
    unsigned side=16,rows=16;
    uint8_t bits=0,color=0,channels=0;
    bool header=false,has_palette=false,has_transparent=false,saw_data=false,data_closed=false;
    size_t row=0,pixel_stride=0,expected=0,palette_size=0;
    std::array<uint8_t,768> palette{};
    std::array<uint8_t,256> alpha{};
    uint16_t transparent[3]{};
};
bool header(const uint8_t* p,size_t n,Info& a,bool pack,bool skin,bool sheet,bool strip,bool large_sheet,bool font_sheet) {
    if(n!=13)return false;
    const auto side=be32(p),rows=be32(p+4);
    if((strip?((side!=16&&side!=32)||rows<side||rows>1024||rows%side):sheet?(!side||side>((large_sheet||font_sheet)?256u:128u)||!rows||rows>(font_sheet?1024u:large_sheet?256u:128u)):skin?(side!=64||(rows!=32&&rows!=64)):(rows!=side||(!pack&&side!=16)||(pack&&side!=16&&side!=32&&side!=64&&side!=128)))||
        p[10]!=0||p[11]!=0||p[12]!=0)return false; // no Adam7/APNG
    a.side=side;a.rows=rows;a.bits=p[8];a.color=p[9];
    const bool packed=a.bits==1||a.bits==2||a.bits==4||a.bits==8;
    switch(a.color) {
        case 0: a.channels=1;if(!packed)return false;break;
        case 2: a.channels=3;if(a.bits!=8)return false;break;
        case 3: a.channels=1;if(!packed)return false;break;
        case 4: a.channels=2;if(a.bits!=8)return false;break;
        case 6: a.channels=4;if(a.bits!=8)return false;break;
        default:return false;
    }
    a.row=(a.side*a.channels*a.bits+7u)/8u;
    a.pixel_stride=std::max<size_t>(1,(a.channels*a.bits+7u)/8u);
    a.expected=a.rows*(a.row+1);
    a.alpha.fill(255);
    a.header=true;
    return a.expected<=(strip?1024*(1+32*4):font_sheet?1024*(1+256*4):large_sheet?256*(1+256*4):raw_max);
}
bool palette(const uint8_t* p,size_t n,Info& a) {
    if(a.has_palette||a.saw_data||a.has_transparent||a.color==0||a.color==4||
       !n||n>768||n%3)return false;
    a.palette_size=n/3;
    if(a.color==3&&a.palette_size>(1u<<a.bits))return false;
    std::copy(p,p+n,a.palette.begin());
    a.has_palette=true;
    return true;
}
bool transparency(const uint8_t* p,size_t n,Info& a) {
    if(a.has_transparent||a.saw_data)return false;
    if(a.color==3) {
        if(!a.has_palette||!n||n>a.palette_size)return false;
        std::copy(p,p+n,a.alpha.begin());
    } else if(a.color==0||a.color==2) {
        if(n!=size_t(a.channels)*2)return false;
        for(unsigned i=0;i<a.channels;++i) {
            a.transparent[i]=be16(p+2*i);
            if(a.transparent[i]>((1u<<a.bits)-1u))return false;
        }
    } else return false; // alpha channel already present
    a.has_transparent=true;
    return true;
}
int paeth(int a,int b,int c) {
    const int p=a+b-c;
    const int da=std::abs(p-a),db=std::abs(p-b),dc=std::abs(p-c);
    if(da<=db&&da<=dc)return a;
    if(db<=dc)return b;
    return c;
}
bool unfilter(uint8_t* raw,const Info& a) {
    const size_t stride=a.row+1;
    for(size_t y=0;y<a.rows;++y) {
        auto* scan=raw+y*stride;
        const auto filter=scan[0];
        auto* row=scan+1;
        if(filter>4)return false;
        const uint8_t* previous=y?row-stride:nullptr;
        for(size_t x=0;x<a.row;++x) {
            int l=x>=a.pixel_stride?row[x-a.pixel_stride]:0;
            int up=previous?previous[x]:0;
            int ul=x>=a.pixel_stride&&previous?previous[x-a.pixel_stride]:0;
            int predict=0;
            switch(filter) {
                case 1:predict=l;break;
                case 2:predict=up;break;
                case 3:predict=(l+up)/2;break;
                case 4:predict=paeth(l,up,ul);break;
                default:break;
            }
            row[x]=static_cast<uint8_t>(int(row[x])+predict);
        }
    }
    return true;
}
unsigned sample(const uint8_t* row,unsigned x,unsigned bits) {
    unsigned offset=x*bits;
    return (row[offset/8]>>(8-bits-offset%8))&((1u<<bits)-1);
}
bool to_rgba(uint8_t* raw,const Info& a,uint8_t* out,unsigned out_side,unsigned out_rows) {
    if(!unfilter(raw,a))return false;
    // Validate every palette index before resampling, including unsampled pixels.
    if(a.color==3)for(unsigned y=0;y<a.rows;++y){
        const auto* row=raw+y*(a.row+1)+1;
        for(unsigned x=0;x<a.side;++x)if(sample(row,x,a.bits)>=a.palette_size)return false;
    }
    for(unsigned oy=0;oy<out_rows;++oy) {
        const unsigned y=(oy*a.rows+a.rows/2)/out_rows;
        const auto* row=raw+y*(a.row+1)+1;
        for(unsigned ox=0;ox<out_side;++ox) {
            const unsigned x=(ox*a.side+a.side/2)/out_side;
            auto* p=out+(oy*out_side+ox)*4;
            p[3]=255;
            if(a.color==0) {
                auto gray=sample(row,x,a.bits);
                p[0]=p[1]=p[2]=static_cast<uint8_t>(gray*255/((1u<<a.bits)-1u));
                if(a.has_transparent&&gray==a.transparent[0])p[3]=0;
            } else if(a.color==2) {
                auto* s=row+x*3;
                std::copy(s,s+3,p);
                if(a.has_transparent&&s[0]==a.transparent[0]&&s[1]==a.transparent[1]&&s[2]==a.transparent[2])p[3]=0;
            } else if(a.color==3) {
                auto index=sample(row,x,a.bits);
                if(index>=a.palette_size)return false;
                std::copy_n(a.palette.data()+index*3,3,p);
                p[3]=a.alpha[index];
            } else if(a.color==4) {
                auto* s=row+x*2;
                p[0]=p[1]=p[2]=s[0];p[3]=s[1];
            } else {
                std::copy_n(row+x*4,4,p);
            }
        }
    }
    return true;
}
}
static bool decode_png(const uint8_t* p,size_t size,uint8_t* out,bool pack,bool skin,unsigned& rows,unsigned* sheet_width=nullptr,bool strip=false,bool large_sheet=false,bool font_sheet=false) {
    static constexpr uint8_t signature[]={137,80,78,71,13,10,26,10};
    if(!p||size<sizeof(signature)||size>((pack||sheet_width)?pack_png_max_bytes:mod_png16_max_bytes)||
       std::memcmp(p,signature,sizeof(signature))!=0)return false;
    size_t pos=sizeof(signature);
    Info a;
    std::unique_ptr<uint8_t[]> raw;
    Inflate inflater;
    for(unsigned chunks=0;chunks<max_chunks;++chunks) {
        if(size-pos<12)return false;
        size_t n=be32(p+pos);
        auto* type=p+pos+4;
        auto* data=p+pos+8;
        if(n>size-pos-12||!valid_tag(type))return false;
        uLong crc=crc32(0,Z_NULL,0);
        crc=crc32(crc,type,static_cast<uInt>(n+4));
        if(crc!=be32(data+n))return false;
        pos+=12+n;
        if(!a.header) {
            if(!named(type,"IHDR")||!header(data,n,a,pack,skin,sheet_width!=nullptr,strip,large_sheet,font_sheet))return false;
            raw.reset(new(std::nothrow) uint8_t[a.expected+1]);
            if(!raw||!inflater.begin(raw.get(),a.expected+1))return false;
        } else if(named(type,"IHDR"))return false;
        else if(named(type,"IDAT")) {
            if(a.data_closed||(a.color==3&&!a.has_palette)||
                !inflater.feed(data,n,a.expected))return false;
            a.saw_data=true;
        } else {
            if(a.saw_data)a.data_closed=true;
            if(named(type,"PLTE")) {if(!palette(data,n,a))return false;}
            else if(named(type,"tRNS")) {if(!transparency(data,n,a))return false;}
            else if(named(type,"IEND")) {
                if(n||!a.saw_data||pos!=size||!inflater.finish(a.expected))return false;
                rows=(skin||sheet_width)?a.rows:16;if(sheet_width)*sheet_width=a.side;return to_rgba(raw.get(),a,out,sheet_width?a.side:skin?64:16,rows);
            } else if(named(type,"acTL")||named(type,"fcTL")||named(type,"fdAT")||
                      (type[0]&0x20u)==0)return false;
            // Ancillary metadata is CRC-checked but never decompressed or
            // interpreted. Raw texture samples, not color-managed display.
        }
    }
    return false;
}
bool decode_mod_png16(const uint8_t* p,size_t n,ModTexturePixels& out){ModTexturePixels tmp{};unsigned rows=0;if(!decode_png(p,n,tmp.data(),false,false,rows))return false;out=tmp;return true;}
bool decode_pack_png16(const uint8_t* p,size_t n,ModTexturePixels& out){ModTexturePixels tmp{};unsigned rows=0;if(!decode_png(p,n,tmp.data(),true,false,rows))return false;out=tmp;return true;}
bool decode_player_skin_png(const uint8_t* p,size_t n,PlayerSkinPixels& out){
    std::unique_ptr<PlayerSkinPixels> tmp(new(std::nothrow) PlayerSkinPixels);
    if(!tmp||!decode_png(p,n,tmp->rgba.data(),false,true,tmp->height))return false;
    out=*tmp;return true;
}
bool decode_actor_sheet_png(const uint8_t* p,size_t n,ActorSheetPixels& out){
    std::unique_ptr<ActorSheetPixels> tmp(new(std::nothrow) ActorSheetPixels);
    if(!tmp||!decode_png(p,n,tmp->rgba.data(),false,false,tmp->height,&tmp->width))return false;
    out=*tmp;return true;
}
bool decode_model_sheet_png(const uint8_t* p,size_t n,ModelSheetPixels& out){
    std::unique_ptr<ModelSheetPixels> tmp(new(std::nothrow) ModelSheetPixels);
    if(!tmp||!decode_png(p,n,tmp->rgba.data(),false,false,tmp->height,&tmp->width,false,true))return false;
    out=*tmp;return true;
}
bool decode_font_sheet_png(const uint8_t* p,size_t n,FontSheetPixels& out){
    std::unique_ptr<FontSheetPixels> tmp(new(std::nothrow) FontSheetPixels);
    if(!tmp||!decode_png(p,n,tmp->rgba.data(),false,false,tmp->height,&tmp->width,false,false,true))return false;
    out=*tmp;return true;
}
bool decode_texture_strip_png(const uint8_t* p,size_t n,TextureStripPixels& out){
    std::unique_ptr<TextureStripPixels> tmp(new(std::nothrow) TextureStripPixels);
    if(!tmp||!decode_png(p,n,tmp->rgba.data(),false,false,tmp->height,&tmp->width,true))return false;
    out=*tmp;return true;
}
bool load_mod_png16(std::istream& in,ModTexturePixels& out) {
    std::unique_ptr<uint8_t[]> bytes(new(std::nothrow) uint8_t[mod_png16_max_bytes+1]);
    if(!bytes)return false;
    in.read(reinterpret_cast<char*>(bytes.get()),mod_png16_max_bytes+1);
    auto n=in.gcount();
    if(in.bad()||!in.eof()||n<0||static_cast<size_t>(n)>mod_png16_max_bytes)return false;
    return decode_mod_png16(bytes.get(),static_cast<size_t>(n),out);
}
}
