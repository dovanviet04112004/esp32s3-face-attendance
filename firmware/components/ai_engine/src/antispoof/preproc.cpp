#include "antispoof/antispoof.hpp"

#include <math.h>

#include "core/pixels.hpp"

namespace ai {

namespace {

// CROP_SCALES["wide"] in ml/data/prepare/celeba_spoof_parquet.py: the context crop (KEHOACH 3).
constexpr float kFaceScale = 2.7f;
constexpr float kPixelMean = 0.0f;
constexpr float kPixelSpan = 255.0f;
// The grid the surface floor is measured on; postproc/preproc.py reads it from here (KEHOACH 3).
constexpr int kSurfaceSide = 81;
constexpr float kSurfaceScale = 1.0f;
// BT.601 luma weights times 256, so a cell's luma stays an integer under 65536.
constexpr unsigned kLumaRed = 77;
constexpr unsigned kLumaGreen = 150;
constexpr unsigned kLumaBlue = 29;
constexpr int kLaplaceRows = 3;

struct Square {
    float left;
    float top;
    float side;
    float reached;
};

// The largest square that fits the frame, capped at scale, slid to hold the face:
// no stretch and no invented context (KEHOACH 3, fitted_box).
Square fitted(const float box[4], float scale, int width, int height)
{
    const float cx = (box[0] + box[2]) / 2.0f;
    const float cy = (box[1] + box[3]) / 2.0f;
    const float face = fmaxf(1.0f, fmaxf(box[2] - box[0], box[3] - box[1]));
    const float limit = fminf(face * scale, fminf(static_cast<float>(width), static_cast<float>(height)));
    const float side = fmaxf(1.0f, floorf(limit));
    Square out;
    out.side = side;
    out.left = fminf(fmaxf(0.0f, rintf(cx - side / 2.0f)), static_cast<float>(width) - side);
    out.top = fminf(fmaxf(0.0f, rintf(cy - side / 2.0f)), static_cast<float>(height) - side);
    out.reached = side / face;
    return out;
}

}  // namespace

esp_err_t crop_face(const ai_engine_frame_t &frame, const float box[4], const TensorView &input,
                    int8_t *out, size_t cap_bytes) noexcept
{
    const int planes = input.valid() && input.rank == 4 ? input.dims[3] : 0;
    if (frame.pixels == nullptr || box == nullptr || !input.valid() || out == nullptr ||
        (planes != kChannels && planes != kChannels + 1)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cap_bytes < input.bytes || input.dims[1] != input.dims[2]) {
        return ESP_ERR_INVALID_SIZE;
    }
    if (box[2] <= box[0] || box[3] <= box[1]) {
        return ESP_ERR_INVALID_ARG;
    }
    const Square face = fitted(box, kFaceScale, frame.width, frame.height);
    const bool cut = resample_square(frame, face.left, face.top, face.side, input.dims[1], out,
                                     Quantizer(input, kPixelMean, kPixelSpan), planes);
    return cut ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

float face_surface(const ai_engine_frame_t &frame, const float box[4]) noexcept
{
    if (frame.pixels == nullptr || box == nullptr || box[2] <= box[0] || box[3] <= box[1]) {
        return -1.0f;
    }
    const Square face = fitted(box, kSurfaceScale, frame.width, frame.height);
    int col_first[kSurfaceSide], col_last[kSurfaceSide], row_first[kSurfaceSide], row_last[kSurfaceSide];
    cell_bounds(face.left, face.side, kSurfaceSide, frame.width, col_first, col_last);
    cell_bounds(face.top, face.side, kSurfaceSide, frame.height, row_first, row_last);
    uint16_t rows[kLaplaceRows][kSurfaceSide];
    uint64_t total = 0;
    uint64_t bend = 0;
    for (int r = 0; r < kSurfaceSide; ++r) {
        uint16_t *below = rows[r % kLaplaceRows];
        for (int c = 0; c < kSurfaceSide; ++c) {
            unsigned mean[kChannels];
            cell_mean(frame, col_first[c], col_last[c], row_first[r], row_last[r], mean);
            const unsigned luma = kLumaRed * mean[0] + kLumaGreen * mean[1] + kLumaBlue * mean[2];
            below[c] = static_cast<uint16_t>(luma);
            total += luma;
        }
        if (r + 1 < kLaplaceRows) {
            continue;
        }
        const uint16_t *above = rows[(r + 1) % kLaplaceRows];
        const uint16_t *centre = rows[(r + 2) % kLaplaceRows];
        for (int c = 1; c + 1 < kSurfaceSide; ++c) {
            const int turn = above[c] + below[c] + centre[c - 1] + centre[c + 1] - 4 * centre[c];
            bend += static_cast<uint64_t>(turn < 0 ? -turn : turn);
        }
    }
    if (total == 0) {
        return 0.0f;
    }
    // Doubles from here on, in the order surface_of of postproc/preproc.py divides, so the two agree.
    const double cells = static_cast<double>(kSurfaceSide) * kSurfaceSide;
    const double inner = static_cast<double>(kSurfaceSide - 2) * (kSurfaceSide - 2);
    return static_cast<float>(static_cast<double>(bend) / inner / (static_cast<double>(total) / cells));
}

}  // namespace ai

extern "C" esp_err_t ai_engine_face_surface(const ai_engine_frame_t *frame, const float box[4], float *surface)
{
    if (frame == nullptr || surface == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    const float measured = ai::face_surface(*frame, box);
    if (measured < 0.0f) {
        return ESP_ERR_INVALID_ARG;
    }
    *surface = measured;
    return ESP_OK;
}
