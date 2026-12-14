#include "importer.h"
#include "vfs.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct Disc {
    std::ifstream f;
    int sectorSize = 2048, dataOffset = 0;
    bool open(const std::string& path, std::string& err) {
        std::string p = path;
        std::string lower = p;
        for (auto& c : lower) c = (char)tolower((unsigned char)c);
        if (lower.size() > 4 && lower.substr(lower.size() - 4) == ".cue") {
            std::ifstream cf(p);
            std::string line, bin;
            while (std::getline(cf, line)) {
                size_t a = line.find("FILE");
                if (a == std::string::npos) continue;
                size_t q1 = line.find('"', a), q2 = q1 == std::string::npos ? q1 : line.find('"', q1 + 1);
                if (q1 != std::string::npos && q2 != std::string::npos) bin = line.substr(q1 + 1, q2 - q1 - 1);
                else {
                    std::string rest = line.substr(a + 4);
                    size_t s = rest.find_first_not_of(' ');
                    if (s == std::string::npos) break;
                    size_t e = rest.find(' ', s);
                    bin = rest.substr(s, e - s);
                }
                break;
            }
            if (bin.empty()) { err = "The .cue file doesn't name a .bin file."; return false; }
            fs::path bp = fs::path(p).parent_path() / fs::path(bin).filename();
            if (!fs::exists(bp)) {
                // case-insensitive search in the same folder
                std::error_code ec;
                for (auto& e : fs::directory_iterator(fs::path(p).parent_path(), ec)) {
                    std::string n = e.path().filename().string(), b2 = bin;
                    for (auto& c : n) c = (char)tolower((unsigned char)c);
                    for (auto& c : b2) c = (char)tolower((unsigned char)c);
                    if (n == b2) { bp = e.path(); break; }
                }
            }
            p = bp.string();
        }
        f.open(p, std::ios::binary);
        if (!f) { err = "Could not open " + p; return false; }
        f.seekg(0, std::ios::end);
        uint64_t size = (uint64_t)f.tellg();
        f.seekg(0);
        unsigned char hdr[16] = {};
        f.read((char*)hdr, 16);
        static const unsigned char sync[12] = {0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0};
        if (memcmp(hdr, sync, 12) == 0) {
            sectorSize = 2352;
            dataOffset = hdr[15] == 2 ? 24 : 16;
        } else if (size % 2352 == 0 && size % 2048 != 0) {
            sectorSize = 2352;
            dataOffset = 16;
        }
        return true;
    }
    bool read(uint32_t lba, uint8_t* out, uint32_t count = 1) {
        for (uint32_t i = 0; i < count; i++) {
            f.seekg((std::streamoff)(lba + i) * sectorSize + dataOffset);
            f.read((char*)out + 2048 * i, 2048);
            if (!f) return false;
        }
        return true;
    }
};

struct Entry {
    std::string name;
    uint32_t lba, size;
    bool dir;
};

std::vector<Entry> readDir(Disc& d, uint32_t lba, uint32_t size) {
    std::vector<Entry> out;
    if (size > 8*1024*1024) return {};
    std::vector<uint8_t> buf(((size + 2047) / 2048) * 2048);
    if (!d.read(lba, buf.data(), (uint32_t)buf.size() / 2048)) return out;
    size_t p = 0;
    while (p < size) {
        uint8_t len = buf[p];
        if (len == 0) { p = (p / 2048 + 1) * 2048; continue; }
        if (len < 34 || len > size-p || buf[p+32] > len-33) return {};
        if (buf[p+25] & 4) { p += len; continue; } // skip Mac resource forks
        Entry e;
        memcpy(&e.lba, &buf[p + 2], 4);
        memcpy(&e.size, &buf[p + 10], 4);
        e.dir = buf[p + 25] & 2;
        uint8_t nl = buf[p + 32];
        e.name.assign((const char*)&buf[p + 33], nl);
        size_t semi = e.name.find(';');
        if (semi != std::string::npos) e.name = e.name.substr(0, semi);
        if (!e.name.empty() && e.name.back() == '.') e.name.pop_back();
        for (auto& c : e.name) c = (char)toupper((unsigned char)c);
        if (!(nl == 1 && (buf[p + 33] == 0 || buf[p + 33] == 1))) out.push_back(e);
        p += len;
    }
    return out;
}

}  // namespace

// Windows data forks from the retail hybrid 1.2 disc, full-size FST cache.
struct GameFile { const char* name; uint32_t size; };
static constexpr GameFile files[] = {
    {"PRODUCT.PF",352}, {"OTII16.EXE",803856}, {"SNDLIB16.DLL",10400},
    {"OREGONII.ENG",519526}, {"OREGONII.DT2",8224}, {"OREGONII.FST",16784651},
    {"OREGONII.HLP",899034}, {"OTIIUSER.HLP",955000}, {"OREGONII.DAT",245651037}
};

// Fixed filenames and lengths also let us detect a partial movie upgrade.
static constexpr GameFile movies[] = {
    {"100.AVI",16476},     {"101.AVI",24757584},     {"1101.AVI",350310},     {"1102.AVI",418534},
    {"1103.AVI",664582},     {"1201.AVI",438790},     {"1202.AVI",859174},     {"1203.AVI",410502},
    {"1204.AVI",502150},     {"1301.AVI",361958},     {"1302.AVI",575494},     {"1303.AVI",754374},
    {"1304.AVI",412582},     {"1305.AVI",510310},     {"1306.AVI",687718},     {"1401.AVI",606310},
    {"1402.AVI",394086},     {"1403.AVI",412630},     {"1404.AVI",383750},     {"1405.AVI",622054},
    {"1501.AVI",597478},     {"1502.AVI",691270},     {"1503.AVI",580070},     {"1601.AVI",578790},
    {"1602.AVI",565190},     {"1603.AVI",563110},     {"1701.AVI",565190},     {"1702.AVI",491254},
    {"1703.AVI",394454},     {"1801.AVI",470438},     {"1802.AVI",491142},     {"1803.AVI",293318},
    {"1804.AVI",390358},     {"1901.AVI",776678},     {"1902.AVI",474726},     {"1903.AVI",359142},
    {"2001.AVI",491142},     {"2002.AVI",487014},     {"2003.AVI",584486},     {"2101.AVI",462262},
    {"2102.AVI",491142},     {"2103.AVI",539942},     {"2201.AVI",768486},     {"2202.AVI",474726},
    {"2203.AVI",390358},     {"2204.AVI",594726},     {"2301.AVI",180710},     {"2302.AVI",448134},
    {"2303.AVI",591142},     {"2401.AVI",136166},     {"2402.AVI",232678},     {"2403.AVI",228422},
    {"2501.AVI",467140},     {"2502.AVI",474694},     {"2503.AVI",500374},     {"2601.AVI",458948},
    {"2602.AVI",487014},     {"2603.AVI",555670},     {"4000.AVI",570198},     {"4001.AVI",517190},
    {"4002.AVI",420372},     {"4003.AVI",490240},     {"4010.AVI",541382},     {"4011.AVI",465990},
    {"4012.AVI",484038},     {"4013.AVI",518854},     {"4100.AVI",545622},     {"4101.AVI",506854},
    {"4103.AVI",551910},     {"4110.AVI",551622},     {"4111.AVI",480134},     {"4113.AVI",601158},
    {"4200.AVI",559958},     {"4201.AVI",434790},     {"4203.AVI",566294},     {"4210.AVI",506566},
    {"4211.AVI",517094},     {"4213.AVI",525190},     {"4300.AVI",334294},     {"4301.AVI",350822},
    {"4400.AVI",525046},     {"4401.AVI",562262},     {"4403.AVI",582726},     {"4410.AVI",516854},
    {"4411.AVI",560182},     {"4413.AVI",586806},     {"4500.AVI",1220486},     {"4503.AVI",1108230},
    {"4510.AVI",1083270},     {"4513.AVI",1120502},     {"4600.AVI",997254},     {"4603.AVI",993158},
    {"4610.AVI",1085318},     {"4613.AVI",1106358},     {"4700.AVI",1118086},     {"4703.AVI",1130630},
    {"4710.AVI",1075030},     {"4713.AVI",1153430},     {"4800.AVI",1171334},     {"4803.AVI",1181958},
    {"4810.AVI",1142662},     {"4813.AVI",1196294},     {"4900.AVI",2839142},     {"4901.AVI",2808422},
};

bool baseImported(const std::string& dataDir) {
    std::error_code ec;
    auto dir = fs::path(dataDir)/"C"/"MECC"/"OTII";
    for (auto file : files)
        if (fs::file_size(dir/file.name,ec) != file.size) return false;
    return true;
}

bool cdImported(const std::string& dataDir) {
    if(!baseImported(dataDir))return false;
    auto dir=fs::path(dataDir)/"C"/"MECC"/"OTII"/"AVI";
    std::error_code ec;
    for(auto movie:movies)
        if(fs::file_size(dir/movie.name,ec)!=movie.size)return false;
    return true;
}

bool importCD(const std::string& imagePath, const std::string& dataDir, std::function<void(float)> progress,
              std::string& error) {
    Disc d;
    if (!d.open(imagePath, error)) return false;
    uint8_t pvd[2048];
    if (!d.read(16, pvd) || memcmp(pvd + 1, "CD001", 5) != 0) {
        error = "This doesn't look like a CD image (no ISO 9660 file system found).";
        return false;
    }
    uint32_t rootLba, rootSize;
    memcpy(&rootLba, pvd + 156 + 2, 4);
    memcpy(&rootSize, pvd + 156 + 10, 4);
    auto root = readDir(d, rootLba, rootSize);
    auto find = [&](const std::string& n) -> const Entry* {
        for (auto& e : root) if (e.name == n) return &e;
        return nullptr;
    };
    auto folder = [&](const char* name) {
        auto dir = find(name);
        return dir && dir->dir ? readDir(d,dir->lba,dir->size) : std::vector<Entry>{};
    };
    root = folder("DATA");
    auto avi = folder("AVI");
    root.insert(root.end(),avi.begin(),avi.end());
    auto fst = folder("FST1");
    root.insert(root.end(),fst.begin(),fst.end());
    fs::path cdir = fs::path(dataDir) / "C" / "MECC" / "OTII";
    std::error_code ec;
    fs::create_directories(cdir/"AVI",ec);
    if(ec){ error=ec.message(); return false; }
    struct Job { std::string name; fs::path dst; };
    std::vector<Job> jobs;
    uint64_t total = 0, done = 0;
    const bool upgrading=baseImported(dataDir) && !cdImported(dataDir);
    auto schedule=[&](GameFile file,const fs::path& folder)->bool {
        auto entry=find(file.name);
        if(!entry || entry->dir || entry->size!=file.size){
            error=std::string("Expected the Oregon Trail II 1.2 CD. Missing or incorrect file ")+file.name;
            return false;
        }
        auto dst=folder/file.name;
        // A registered copy stores the player's details in this file.
        if(!strcmp(file.name,"PRODUCT.PF") && fs::file_size(dst,ec)==file.size)return true;
        jobs.push_back({file.name,dst});
        total+=file.size;
        return true;
    };
    if(!upgrading)
        for(auto file:files)if(!schedule(file,cdir))return false;
    for(auto file:movies)if(!schedule(file,cdir/"AVI"))return false;
    std::vector<uint8_t> buf(2048 * 64);
    for (auto& j : jobs) {
        const Entry* e = find(j.name);
        if (!e) continue;
        fs::path tmp = j.dst;
        tmp += ".part";
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        if (!o) { error = "Could not write " + tmp.string(); return false; }
        uint32_t remain = e->size, lba = e->lba;
        while (remain) {
            uint32_t secs = std::min<uint32_t>(64, (remain + 2047) / 2048);
            if (!d.read(lba, buf.data(), secs)) { error = "Read error in the CD image (it may be incomplete)."; return false; }
            uint32_t n = std::min<uint32_t>(remain, secs * 2048);
            o.write((const char*)buf.data(), n);
            remain -= n;
            lba += secs;
            done += n;
            if (progress && total) progress((float)done / (float)total);
        }
        o.close();
        if(!o){error="Could not finish writing "+tmp.string();return false;}
    }
    for(auto& j:jobs){
        fs::path tmp=j.dst;
        tmp+=".part";
        fs::rename(tmp, j.dst, ec);
        if (ec) { error = "Could not write " + j.dst.string(); return false; }
    }
    if (!cdImported(dataDir)) {
        error = "The game data on this CD image is not the expected version (OREGONII.DAT has the wrong size).";
        return false;
    }
    if(upgrading && fs::exists(cdir/"OREGONII.INI")){
        // The 0.1 build always wrote vfw=off. Change just this setting once.
        w16::iniSet((cdir/"OREGONII.INI").string(),"game","vfw","on");
    }
    return true;
}

void prepareDrives(const std::string& dataDir) {
    fs::path win = fs::path(dataDir) / "C" / "WINDOWS";
    fs::create_directories(win / "SYSTEM");
    fs::create_directories(win / "TEMP");
    auto ini = fs::path(dataDir)/"C"/"MECC"/"OTII"/"OREGONII.INI";
    if (!fs::exists(ini)) {
        std::ofstream f(ini, std::ios::binary);
        f << "[Sound]\r\nmusic=on\r\nsfx=on\r\nspeech=on\r\nbuffers=20,2000\r\n"
             "[cdrom]\r\nrsrcpath=C:\\MECC\\OTII\\\r\n[game]\r\nspeed=2\r\nintromovieID=100\r\nvfw=on\r\n[scores]\r\n";
    }
}
