#include "avi.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace {
struct Invalid {};
void require(bool ok) { if(!ok) throw Invalid{}; }
struct Reader {
    const uint8_t* p;
    size_t left;
    Reader take(size_t n) {
        require(n<=left);
        Reader part{p,n};
        p+=n;
        left-=n;
        return part;
    }
    unsigned byte() { return *take(1).p; }
    unsigned be16() { unsigned a=byte(); return (a<<8)|byte(); }
    unsigned be24() { unsigned a=byte(); return (a<<16)|be16(); }
    unsigned le32() {
        auto a=take(4).p;
        return a[0]|(a[1]<<8)|(a[2]<<16)|(unsigned(a[3])<<24);
    }
    bool tag(const char* id) const {return left>=4 && !memcmp(p,id,4);}
};
uint32_t rgb(int r,int g,int b) {
    return 0xff000000u | (std::clamp(r,0,255)<<16) | (std::clamp(g,0,255)<<8) | std::clamp(b,0,255);
}
// Cinepak stores each group of 32 flag bits before its variable-length data.
struct Flags {
    Reader& input;
    unsigned word=0, mask=0;
    bool bit() {
        if(!mask){
            unsigned hi=input.be16();
            word=(hi<<16)|input.be16();
            mask=0x80000000u;
        }
        bool value=word&mask;
        mask>>=1;
        return value;
    }
};
}

bool Avi::open(const std::string& path) {
    *this=Avi{};
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<12 || file.tellg()>32*1024*1024)return false;
    std::vector<uint8_t> bytes(size_t(file.tellg()));
    file.seekg(0);
    if(!file.read((char*)bytes.data(),bytes.size()))return false;
    try {
        Reader in{bytes.data(),bytes.size()};
        require(in.take(4).tag("RIFF"));
        auto size=in.le32();
        auto riff=in.take(size);
        require(riff.take(4).tag("AVI "));
        bool video=false,format=false,audio=false;
        auto chunks=[&](auto& self,Reader list,int depth,bool media)->void {
            require(depth<=5);
            while(list.left>=8) {
                auto id=list.take(4);
                auto n=list.le32();
                auto chunk=list.take(n);
                if(n&1)list.take(1);
                if(id.tag("LIST")) {
                    auto type=chunk.take(4);
                    self(self,chunk,depth+1,media || type.tag("movi"));
                } else if(id.tag("avih")) {
                    frameUs=chunk.le32();
                    require(frameUs>=10000 && frameUs<=1000000);
                } else if(id.tag("strh")) {
                    video=chunk.tag("vids");
                    audio=chunk.tag("auds");
                } else if(id.tag("strf") && video) {
                    require(chunk.le32()==40);
                    width=chunk.le32(); height=chunk.le32();
                    require(width>0 && width<=640 && height>0 && height<=480);
                    auto planesBits=chunk.le32();
                    cine=chunk.tag("cvid");
                    auto compression=chunk.le32();
                    require(cine ? planesBits==0x180001 : planesBits==0x80001 && compression==1);
                    if(!cine){
                        chunk.take(20);
                        for(auto& c:colors)c=0xff000000|(chunk.le32()&0xffffff);
                    }
                    format=true;
                } else if(id.tag("strf") && audio) {
                    require(chunk.le32()==0x10001 && chunk.le32()==22050);
                    chunk.take(4);
                    require(chunk.le32()==0x80001);
                } else if(media && (id.tag("00dc") || id.tag("00dx"))) {
                    require(frames.size()<3000);
                    frames.emplace_back(chunk.p,chunk.p+n);
                } else if(media && id.tag("01wb")){
                    pcm.insert(pcm.end(),chunk.p,chunk.p+n);
                }
            }
        };
        chunks(chunks,riff,0,false);
        require(frameUs && format && !frames.empty());
        pixels.assign(width*height,cine?0xff000000:colors[0]);
        return true;
    } catch(Invalid&) {return false;}
}

bool Avi::next() {
    if(position>=count())return false;
    try {
        auto& frame=frames[position++];
        if(!frame.empty()){
            if(cine)cinepak(frame);
            else rle(frame);
        }
        return true;
    } catch(Invalid&) {return false;}
}

void Avi::rle(const std::vector<uint8_t>& data) {
    Reader src{data.data(),data.size()};
    int x=0,y=height-1;
    for(;;){
        unsigned run=src.byte(),v=src.byte();
        if(!run){
            if(v==0){x=0;--y;continue;}
            if(v==1)return;
            if(v==2){x+=src.byte();y-=src.byte();continue;}
        }
        int n=run?run:v;
        require(y>=0 && x+n<=width);
        for(int i=0;i<n;i++)pixels[y*width+x++]=colors[run?v:src.byte()];
        if(!run && (n&1))src.byte();
    }
}

void Avi::cinepak(const std::vector<uint8_t>& data) {
    Reader src{data.data(),data.size()};
    bool independent=src.byte()&1;
    src.be24();
    int padded=(width+3)&~3;
    require(src.be16()==unsigned(padded) && src.be16()==unsigned(height));
    unsigned strips=src.be16();
    require(strips && strips<=32);
    books.resize(strips);
    int top=0;
    for(unsigned s=0;s<strips;s++){
        if(s && !independent)books[s]=books[s-1];
        auto& book=books[s];
        src.byte();
        auto size=src.be24();
        require(size>=12);
        Reader strip=src.take(size-4);
        require(strip.be16()==0 && strip.be16()==0);
        int bottom=top+strip.be16();
        require(bottom<=height && strip.be16()==unsigned(padded));
        while(strip.left>=4){
            auto type=strip.byte(),n=strip.be24();
            require(n>=4);
            Reader chunk=strip.take(n-4);
            Flags bits{chunk};
            if(type>=0x20 && type<=0x23){
                auto& entries=(type&2)?book.coarse:book.fine;
                for(auto& entry:entries){
                    if(!chunk.left && !bits.mask)break;
                    if((type&1) && !bits.bit())continue;
                    auto luma=chunk.take(4).p;
                    int u=int8_t(chunk.byte()),v=int8_t(chunk.byte());
                    for(int k=0;k<4;k++){
                        int y=luma[k];
                        entry[k]=rgb(y+2*v,y-u/2-v,y+2*u);
                    }
                }
                continue;
            }
            require(type>=0x30 && type<=0x32);
            for(int y=top;y<bottom;y+=4)for(int x=0;x<padded;x+=4){
                if(type==0x31 && !bits.bit())continue;
                bool fine=type!=0x32 && bits.bit();
                auto indices=chunk.take(fine?4:1).p;
                for(int j=0;j<4 && y+j<height;j++)for(int i=0;i<4 && x+i<width;i++){
                    int quadrant=(j&2)+(i>>1);
                    pixels[(y+j)*width+x+i]=fine ?
                        book.fine[indices[quadrant]][(j%2)*2+i%2] :
                        book.coarse[indices[0]][quadrant];
                }
            }
        }
        top=bottom;
    }
    require(top==height);
}
