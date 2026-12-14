#include "gfx/png_writer.hpp"

#include <cstring>

namespace gfx {

namespace {

constexpr int kMinMatch = 3;
constexpr int kMaxMatch = 258;
constexpr size_t kChunkHeader = 8;   // Length, tag
constexpr size_t kChunkTrailer = 4;  // CRC

// CRC-32 a nibble at a time: 64 bytes of table rather than 1 KB, and the
// whole file is a few tens of KB.
constexpr uint32_t kCrcNibble[16] = {
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
    0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
};

uint32_t crc32(const uint8_t* p, size_t n) {
    uint32_t c = 0xFFFFFFFFU;
    for (size_t i = 0; i < n; ++i) {
        c ^= p[i];
        c = (c >> 4) ^ kCrcNibble[c & 0x0F];
        c = (c >> 4) ^ kCrcNibble[c & 0x0F];
    }
    return ~c;
}

void put_be32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v >> 24);
    p[1] = static_cast<uint8_t>(v >> 16);
    p[2] = static_cast<uint8_t>(v >> 8);
    p[3] = static_cast<uint8_t>(v);
}

// Deflate length codes 257..285 (RFC 1951, 3.2.5).
constexpr uint16_t kLenBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                   31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                   2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

// High bits replicated into the low ones, so full scale stays full scale.
void to_rgb888(uint16_t c, uint8_t rgb[3]) {
    const unsigned r = (c >> 11) & 0x1F;
    const unsigned g = (c >> 5) & 0x3F;
    const unsigned b = c & 0x1F;
    rgb[0] = static_cast<uint8_t>((r << 3) | (r >> 2));
    rgb[1] = static_cast<uint8_t>((g << 2) | (g >> 4));
    rgb[2] = static_cast<uint8_t>((b << 3) | (b >> 2));
}

}  // namespace

bool PngWriter::begin(int width, int height) {
    ok_ = width > 0 && height > 0 && buf_ != nullptr && cap_ >= min_buffer(width);
    if (!ok_) {
        return false;
    }
    width_ = width;
    rows_left_ = height;

    // The row above the first is defined as zeros, which is also black.
    const size_t prev_bytes = static_cast<size_t>(width) * 2;
    std::memset(buf_, 0, prev_bytes);
    out_ = buf_ + prev_bytes;
    out_cap_ = cap_ - prev_bytes;

    static constexpr uint8_t kSignature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::memcpy(out_, kSignature, sizeof(kSignature));
    out_len_ = sizeof(kSignature);

    uint8_t ihdr[13] = {};
    put_be32(ihdr, static_cast<uint32_t>(width));
    put_be32(ihdr + 4, static_cast<uint32_t>(height));
    ihdr[8] = 8;  // Bits per channel
    ihdr[9] = 2;  // RGB
    chunk("IHDR", ihdr, sizeof(ihdr));

    open_idat();
    idat_byte(0x78);  // zlib: deflate, 32 KB window
    idat_byte(0x01);
    bits(1, 1);  // Final block
    bits(1, 2);  // Fixed Huffman codes
    return ok_;
}

bool PngWriter::row(const uint16_t* px) {
    if (!ok_ || rows_left_ <= 0) {
        ok_ = false;
        return false;
    }
    --rows_left_;
    raw_byte(2);  // Filter: Up
    for (int x = 0; x < width_; ++x) {
        uint16_t above = 0;
        uint8_t* const slot = buf_ + static_cast<size_t>(x) * 2;
        std::memcpy(&above, slot, sizeof(above));
        std::memcpy(slot, &px[x], sizeof(above));
        uint8_t cur[3];
        uint8_t up[3];
        to_rgb888(px[x], cur);
        to_rgb888(above, up);
        for (int i = 0; i < 3; ++i) {
            raw_byte(static_cast<uint8_t>(cur[i] - up[i]));
        }
    }
    // Adler-32 sums, reduced once a row. Safe up to 5552 bytes between
    // reductions, i.e. images up to 1850 px wide.
    adler_a_ %= 65521;
    adler_b_ %= 65521;
    return ok_;
}

bool PngWriter::finish() {
    if (!ok_ || rows_left_ != 0) {
        ok_ = false;
        return false;
    }
    flush_run();
    huffman(0, 7);  // End of block
    if (bit_count_ > 0) {
        bits(0, 8 - bit_count_);
    }
    uint8_t adler[4];
    put_be32(adler, (adler_b_ << 16) | adler_a_);
    for (const uint8_t b : adler) {
        idat_byte(b);
    }
    close_idat();
    chunk("IEND", nullptr, 0);
    send();
    return ok_;
}

// ---- Raw bytes -> deflate symbols ----

void PngWriter::raw_byte(uint8_t b) {
    adler_a_ += b;
    adler_b_ += adler_a_;
    if (b == last_ && run_ < kMaxMatch) {
        ++run_;
        return;
    }
    flush_run();
    if (b == last_) {
        run_ = 1;  // The run was full; carry on with another
        return;
    }
    literal(b);
    last_ = b;
}

void PngWriter::flush_run() {
    if (run_ >= kMinMatch) {
        match(run_);
    } else {
        for (int i = 0; i < run_; ++i) {
            literal(static_cast<uint8_t>(last_));
        }
    }
    run_ = 0;
}

void PngWriter::literal(uint8_t b) {
    if (b < 144) {
        huffman(0x30U + b, 8);
    } else {
        huffman(0x190U + (b - 144U), 9);
    }
}

void PngWriter::match(int len) {
    int i = 28;
    while (kLenBase[i] > len) {
        --i;
    }
    const int symbol = 257 + i;
    if (symbol < 280) {
        huffman(static_cast<unsigned>(symbol - 256), 7);
    } else {
        huffman(0xC0U + static_cast<unsigned>(symbol - 280), 8);
    }
    bits(static_cast<unsigned>(len - kLenBase[i]), kLenExtra[i]);
    huffman(0, 5);  // Distance 1
}

// ---- Symbols -> bits -> IDAT chunks ----

// Huffman codes go most significant bit first; everything else in deflate
// is least significant first.
void PngWriter::huffman(unsigned code, int len) {
    unsigned reversed = 0;
    for (int i = 0; i < len; ++i) {
        reversed = (reversed << 1) | ((code >> i) & 1U);
    }
    bits(reversed, len);
}

void PngWriter::bits(unsigned value, int count) {
    bit_buf_ |= static_cast<uint32_t>(value) << bit_count_;
    bit_count_ += count;
    while (bit_count_ >= 8) {
        idat_byte(static_cast<uint8_t>(bit_buf_));
        bit_buf_ >>= 8;
        bit_count_ -= 8;
    }
}

void PngWriter::idat_byte(uint8_t b) {
    if (out_len_ + 1 + kChunkTrailer > out_cap_) {
        close_idat();
        send();
        open_idat();
    }
    out_[out_len_++] = b;
}

// A PNG may split its data over any number of IDAT chunks, so each buffer
// is one complete chunk and no length ever has to be patched on the card.
void PngWriter::open_idat() {
    idat_start_ = out_len_;
    std::memcpy(out_ + idat_start_ + 4, "IDAT", 4);
    out_len_ += kChunkHeader;
}

void PngWriter::close_idat() {
    uint8_t* const p = out_ + idat_start_;
    const size_t len = out_len_ - idat_start_ - kChunkHeader;
    put_be32(p, static_cast<uint32_t>(len));
    put_be32(out_ + out_len_, crc32(p + 4, len + 4));
    out_len_ += kChunkTrailer;
}

void PngWriter::chunk(const char* tag, const uint8_t* data, size_t len) {
    if (out_len_ + kChunkHeader + len + kChunkTrailer > out_cap_) {
        send();
    }
    uint8_t* const p = out_ + out_len_;
    put_be32(p, static_cast<uint32_t>(len));
    std::memcpy(p + 4, tag, 4);
    if (len > 0) {
        std::memcpy(p + kChunkHeader, data, len);
    }
    put_be32(p + kChunkHeader + len, crc32(p + 4, len + 4));
    out_len_ += kChunkHeader + len + kChunkTrailer;
}

void PngWriter::send() {
    if (ok_ && out_len_ > 0) {
        ok_ = sink_(ctx_, out_, out_len_);
    }
    out_len_ = 0;
}

}  // namespace gfx
