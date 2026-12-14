// Win16 MCIWnd subset used by OTII. The game chooses which AVI to play,
// positions the child window and polls the mode while it handles input.
#include <SDL.h>
#include <algorithm>
#include <map>
#include "avi.h"
#include "emu.h"
#include "host.h"
#include "vfs.h"
#include "win16.h"

namespace w16 {
namespace {
struct Movie {
    Avi video;
    std::string path;
    uint32_t start=0;
    bool playing=false, failed=false;
    SDL_AudioDeviceID audio=0;

    void stop(){
        if(audio){SDL_CloseAudioDevice(audio);audio=0;}
        if(playing)logf("AVI stopped at frame %zu of %zu",video.position,video.count());
        playing=false;
    }
    void play(){
        stop();
        if(failed || !video.count())return;
        if(video.position && !video.open(path)){failed=true;return;}
        if(!video.pcm.empty() && !host::isHeadless()){
            SDL_AudioSpec spec{};
            spec.freq=22050;spec.format=AUDIO_U8;spec.channels=1;spec.samples=512;
            audio=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
            if(!audio || SDL_QueueAudio(audio,video.pcm.data(),(Uint32)video.pcm.size())!=0)
                logf("AVI audio unavailable: %s",SDL_GetError());
            if(audio)SDL_PauseAudioDevice(audio,0);
        }
        start=nowMs();
        playing=true;
        update();
    }
    void update(){
        if(!playing)return;
        auto target=uint64_t(nowMs()-start)*1000/video.frameUs;
        while(video.position<=target && video.position<video.count()){
            if(!video.next()){failed=true;stop();return;}
        }
        if(target>=video.count())stop();
    }
};
std::map<uint16_t,Movie> movies;
}

void registerVideo(Emu& emu){
    emu.registerApi("MSVIDEO",2,"VideoForWindowsVersion",0,[](Emu& e,Args&){e.retl(0x010a0000);});
    emu.registerApi("MSVIDEO",250,"MCIWndCreate",-2,[](Emu& e,Args& a){
        // cdecl: arguments start with the parent handle at the low end.
        auto p=a.base;
        auto h=createWindow(0,"MCIWND","",e.mem->rd(p+4),0,0,1,1,e.mem->rw(p),0,e.mem->rw(p+2),0);
        if(h){
            movies.try_emplace(h);
            auto file=e.mem->rd(p+8);
            if(file)sendMessage(h,0x803,0,file);
        }
        e.retw(h);
    });
}

uint32_t movieProc(Wnd* w,uint16_t msg,uint16_t wp,uint32_t lp){
    auto it=movies.find(w->h);
    if(it==movies.end())return defWindowProc(w,msg,wp,lp);
    auto& movie=it->second;
    switch(msg){
        case 0x803: { // MCI_OPEN
            movie.stop();
            auto name=g_emu->str(lp);
            movie.path=g_vfs.toHost(name);
            movie.failed=movie.path.empty() || !movie.video.open(movie.path);
            logf("AVI %s %s (%zu frames)",name.c_str(),movie.failed?"failed":"opened",movie.video.count());
            return movie.failed?1:0;
        }
        case 0x806: movie.play();return movie.failed?1:0;
        case 0x808: case 0x804: movie.stop();return 0;
        case 0x46a: // MCIWNDM_GETMODE
            movie.update();
            return movie.playing?526:525;
        case 0x480: // MCIWNDM_GETERROR
            if(lp && wp)g_emu->wstr(lp,movie.failed?"Unable to play AVI":"",wp);
            return movie.failed?1:0;
        case 0x47f: return 0; // true color output, no shared Win16 palette
        case 0x464: return w->h;
        case WM_DESTROY: movie.stop();movies.erase(it);return 0;
    }
    return defWindowProc(w,msg,wp,lp);
}

bool closeMovie(uint16_t device){
    auto it=movies.find(device);
    if(it==movies.end())return false;
    it->second.stop();
    return true;
}

void drawMovies(std::vector<uint32_t>& rgba){
    for(auto& item:movies){
        auto w=wndGet(item.first);
        auto& m=item.second;
        if(!w || !isVisible(w) || !m.playing)continue;
        m.update();
        const auto& v=m.video;
        auto r=w->cr;
        if(!m.playing || r.empty())continue;
        auto clip=visibleRegion(w,true).intersect(Rect(0,0,Sys::W,Sys::H));
        for(auto part:clip.rects)for(int y=part.t;y<part.b;y++){
            int row=(y-r.t)*v.height/r.h();
            for(int x=part.l;x<part.r;x++)
                rgba[y*Sys::W+x]=v.pixels[row*v.width+(x-r.l)*v.width/r.w()];
        }
    }
}
void stopMovies(){
    for(auto& item:movies)item.second.stop();
    movies.clear();
}
} // namespace w16
