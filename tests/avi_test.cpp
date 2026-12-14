#include "../src/avi.h"
#include <cstdio>
#include <filesystem>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    int count=0,failed=0,total=0;
    for(auto& f:std::filesystem::directory_iterator(argv[1])){
        if(f.path().extension()!=".AVI")continue;
        Avi movie;
        bool ok=movie.open(f.path().string());
        while(ok && movie.position<movie.count())ok=movie.next();
        if(!ok){printf("Invalid %s at %zu\n",f.path().filename().string().c_str(),movie.position);failed++;}
        total+=movie.position;
        count++;
    }
    printf("%d movies, %d frames, %d errors\n",count,total,failed);
    return (failed || count!=104 || total!=8701)?1:0;
}
