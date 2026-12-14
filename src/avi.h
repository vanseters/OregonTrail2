#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Sequential decoder for the two AVI encodings on the 1.2 disc. Keep only
// compressed packets and the most recent frame; both codecs use deltas.
class Avi {
public:
    bool open(const std::string& path);
    bool next();
    int width=0, height=0;
    unsigned frameUs=0;
    size_t position=0;
    size_t count() const { return frames.size(); }
    std::vector<uint32_t> pixels;
    std::vector<uint8_t> pcm; // unsigned mono 22050 Hz
private:
    using Block=std::array<uint32_t,4>;
    struct Books { std::array<Block,256> fine{}, coarse{}; };
    std::vector<Books> books;
    std::array<uint32_t,256> colors{};
    std::vector<std::vector<uint8_t>> frames;
    bool cine=false;
    void rle(const std::vector<uint8_t>& data);
    void cinepak(const std::vector<uint8_t>& data);
};
