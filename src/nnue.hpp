#pragma once

#include "global.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <arm_neon.h>

constexpr size_t kInputLayerSize = 768;
constexpr size_t kAccumalatorSize = 1024;
constexpr int32_t kScale = 400;
constexpr int32_t QA = 255;
constexpr int32_t QB = 64;

class Board; // forward declaration

// Square: 0 - 63
// PieceType: queen = 0, rook = 1, bishop = 2, knight = 3, pawn = 4, king = 5
// Side: White = 0, Black = 1

class Accumulator
{
public:
    std::array<int16_t, kAccumalatorSize> values_{};
};

class AccumulatorPair
{
public:
    Accumulator white_accumulator_;
    Accumulator black_accumulator_;
};

// Side-to-move relative: our pieces first, their pieces second, board flipped when black is to move.
inline size_t PieceToIndex(Piece piece, Square sqr, Color color, Color stm)
{
    const size_t rel_color = (color == stm) ? 0 : 1;
    const size_t rel_sqr = (stm == Color::kWhite) ? static_cast<size_t>(sqr)
                                                  : (static_cast<size_t>(sqr) ^ 56);
    return (rel_color * 384) + (static_cast<size_t>(piece) * 64) + rel_sqr;
}

namespace Nnue
{
    // input -> accumulator
    // [input][accumulator_weight]
    extern const std::array<std::array<int16_t, kAccumalatorSize>, kInputLayerSize> accum_weights;
    extern const std::array<int16_t, kAccumalatorSize> accum_biases;

    // accumulator -> output
    extern const std::array<int16_t, kAccumalatorSize> output_weights;
    extern const int32_t output_bias;

    // Centipawns from the side to move's point of view.
    inline int Forward(const Accumulator& acc)
    {
        static_assert(kAccumalatorSize % 32 == 0, "NEON forward requires groups of 32 values");

        const int16x8_t zero = vdupq_n_s16(0);
        const int16x8_t upper = vdupq_n_s16(QA);
        std::array<int32x4_t, 4> sum_low{};
        std::array<int32x4_t, 4> sum_high{};

        for (size_t remaining{kAccumalatorSize}; remaining != 0; remaining -= 32)
        {
            const size_t i = kAccumalatorSize - remaining;
            std::array<int16x8_t, 4> hidden;
            std::array<int16x8_t, 4> weights;
            // Keep four blocks independent so multiply-accumulates can overlap.
            #pragma unroll
            for (size_t block{}; block < 4; ++block)
            {
                const size_t offset = i + block * 8;
                int16x8_t values = vld1q_s16(&acc.values_[offset]);
                hidden[block] = vmaxq_s16(vminq_s16(values, upper), zero);
                weights[block] = vld1q_s16(&output_weights[offset]);
            }

            #pragma unroll
            for (size_t block{}; block < 4; ++block)
            {
                // Widen products to 32 bits before accumulating each half.
                sum_low[block] = vmlal_s16(sum_low[block], vget_low_s16(hidden[block]), vget_low_s16(weights[block]));
                sum_high[block] = vmlal_high_s16(sum_high[block], hidden[block], weights[block]);
            }
        }

        const int32x4_t low = vaddq_s32(vaddq_s32(sum_low[0], sum_low[1]), vaddq_s32(sum_low[2], sum_low[3]));
        const int32x4_t high = vaddq_s32(vaddq_s32(sum_high[0], sum_high[1]), vaddq_s32(sum_high[2], sum_high[3]));
        const int32_t sum = vaddvq_s32(vaddq_s32(low, high));
        return static_cast<int>((static_cast<int64_t>(sum) + output_bias) * kScale / (QA * QB));
    }

    inline void Add(Accumulator* accumulator, size_t input_idx)
    {
        for (size_t i{}; i < kAccumalatorSize; i += 8)
        {
            int16x8_t values = vld1q_s16(&accumulator->values_[i]);
            int16x8_t weights = vld1q_s16(&accum_weights[input_idx][i]);
            values = vaddq_s16(values, weights);
            
            vst1q_s16(&accumulator->values_[i], values);
        }
    }

    inline void Sub(Accumulator* accumulator, size_t input_idx)
    {
        for (size_t i{}; i < kAccumalatorSize; i += 8)
        {
            int16x8_t values = vld1q_s16(&accumulator->values_[i]);
            int16x8_t weights = vld1q_s16(&accum_weights[input_idx][i]);
            values = vsubq_s16(values, weights);
            
            vst1q_s16(&accumulator->values_[i], values);
        }
    }

    // Rebuilds the accumulator from scratch: bias + every active feature. Defined in nnue.cpp.
    void InitAccumulator(Accumulator* accumulator, Board& board, Color stm);
}
