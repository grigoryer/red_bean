#include "nnue.hpp"
#include "board.hpp"

namespace Nnue
{

void InitAccumulator(Accumulator* accumulator, Board& board, Color stm)
{
    accumulator->values_ = accum_biases; // start from the bias

    Bitboard black_pieces = board.GetColorBB(Color::kBlack);
    for (size_t sqr{}; sqr < kSquareCount; sqr++)
    {
        Piece piece = board.GetPieceOnSquare(static_cast<Square>(sqr));

        if (piece == Piece::kNone)
        {
            continue;
        }

        Color color = ((black_pieces >> sqr) & 1) ? Color::kBlack : Color::kWhite;
        Add(accumulator, PieceToIndex(piece, static_cast<Square>(sqr), color, stm));
    }
}

}
