#pragma once

#include <cstddef>
#include <cstdint>

namespace gfx {

// Streaming PNG encoder: RGB565 rows in, an 8-bit RGB PNG out.
//
// Neither the image nor the compressed file is ever held whole, which is
// what lets a Pico 1 save a 320x320 screen (#19). The caller lends one
// buffer; everything else is a few words of state.
//
// The compression is deliberately the smallest that earns its place: each
// row is stored as its difference from the row above (PNG filter "Up"), and
// runs of a repeated byte become deflate matches at distance 1, in one
// fixed-Huffman block. No window to search and no tables to build. A
// calculator screen is mostly repeated rows, so this is typically ~15 KB
// against 307 KB raw.
class PngWriter {
public:
    // Receives the file in order, in pieces of up to the buffer's size.
    // Returning false aborts the encode.
    using Sink = bool (*)(void* ctx, const uint8_t* data, size_t len);

    // Smallest buffer that works for an image `width` pixels wide. More
    // means fewer sink calls, not a smaller file.
    static constexpr size_t min_buffer(int width) { return static_cast<size_t>(width) * 2 + 128; }

    PngWriter(uint8_t* buf, size_t cap, Sink sink, void* ctx)
        : buf_(buf), cap_(cap), sink_(sink), ctx_(ctx) {}

    // Then exactly `height` calls to row(), then finish(). Each returns
    // false once anything has failed, and stays false, so a caller may
    // check only finish().
    bool begin(int width, int height);
    bool row(const uint16_t* px);
    bool finish();

private:
    void raw_byte(uint8_t b);
    void flush_run();
    void literal(uint8_t b);
    void match(int len);
    void huffman(unsigned code, int len);
    void bits(unsigned value, int count);
    void idat_byte(uint8_t b);
    void open_idat();
    void close_idat();
    void chunk(const char* tag, const uint8_t* data, size_t len);
    void send();

    // Laid out as [previous row, 2 bytes a pixel][pending output].
    uint8_t* buf_;
    size_t cap_;
    Sink sink_;
    void* ctx_;

    bool ok_ = false;
    int width_ = 0;
    int rows_left_ = 0;

    uint8_t* out_ = nullptr;
    size_t out_cap_ = 0;
    size_t out_len_ = 0;
    size_t idat_start_ = 0;

    uint32_t bit_buf_ = 0;
    int bit_count_ = 0;
    int last_ = -1;  // Previous raw byte; -1 before the first
    int run_ = 0;    // Repeats of it not yet written
    uint32_t adler_a_ = 1;
    uint32_t adler_b_ = 0;
};

}  // namespace gfx
