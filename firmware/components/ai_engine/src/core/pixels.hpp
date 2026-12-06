/** Pixels shared by every branch: unpacking the camera's RGB565, sampling a
 *  frame, and writing 0..255 values into an int8 tensor under its quantisation.
 *  @ctx any | non-blocking | knows no model by name (KEHOACH 4.5.6)
 */
#pragma once

#include <stdint.h>

#include "ai_engine.h"
#include "core/tensor_view.hpp"

namespace ai {

constexpr int kChannels = 3;
constexpr int kByteLevels = 256;

/** One channel's 0..255 value to the tensor's int8 after (v - mean) / span. */
class Quantizer {
public:
    Quantizer(const TensorView &tensor, float mean, float span) noexcept;
    int8_t operator()(float value) const noexcept;
    int8_t byte(unsigned value) const noexcept { return table_[value]; }

private:
    float mean_;
    float span_;
    float inverse_scale_;
    int zero_point_;
    int8_t table_[kByteLevels];
};

/** The three 8-bit channels of one RGB565 word, high bits replicated into the low ones. */
void unpack_rgb565(uint16_t word, unsigned rgb[kChannels]) noexcept;

/** One word of the frame, put the way round unpack_rgb565 reads it. */
inline uint16_t frame_word(const ai_engine_frame_t &frame, size_t index) noexcept
{
    const uint16_t word = frame.pixels[index];
    return frame.high_byte_first ? static_cast<uint16_t>((word >> 8) | (word << 8)) : word;
}

/** Bilinear sample at a fractional position, clamped to the frame border. */
void sample_bilinear(const ai_engine_frame_t &frame, float x, float y, float rgb[kChannels]) noexcept;

/** Inclusive source range [first[i], last[i]] of each of count cells laid over
 *  [origin, origin + span), clamped to limit pixels.
 */
void cell_bounds(float origin, float span, int count, int limit, int *first, int *last) noexcept;

/** Mean 0..255 channels of one inclusive source rectangle, each rounded half up. */
void cell_mean(const ai_engine_frame_t &frame, int col_first, int col_last, int row_first, int row_last,
               unsigned mean[kChannels]) noexcept;

/** Resample one frame rectangle onto a size x size x planes int8 block by area
 *  averaging; planes 4 appends per-pixel saturation, which a convolution cannot
 *  derive from the three beside it (KEHOACH 3, measurements 38).
 *  @ret false with out untouched when size passes kMaxSidePx
 */
bool resample_square(const ai_engine_frame_t &frame, float left, float top, float side, int size, int8_t *out,
                     const Quantizer &quant, int planes = kChannels) noexcept;

/** Resample the whole frame to new_w x new_h by area averaging, writing NHWC int8
 *  rows of out_w pixels starting at out; out must hold new_h rows of out_w pixels.
 *  @ret false with out untouched when a side passes kMaxSidePx
 */
bool resample_frame(const ai_engine_frame_t &frame, int new_w, int new_h, int8_t *out, int out_w,
                    const Quantizer &quant) noexcept;

}  // namespace ai
