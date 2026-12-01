# Red Bean

**[Play Red Bean on Lichess](https://lichess.org/@/RedBeanTree)**

Challenge `RedBeanTree` when it’s online or browse its past games. Red Bean is a C++17 chess engine that uses iterative-deepening alpha-beta search and a quantized neural network to evaluate positions. It speaks the Universal Chess Interface (UCI).

## Move-making and NNUE

Search reuses a single board within each worker. It makes a candidate move, searches the resulting position, then undoes the move before trying the next candidate. The board stores both bitboards for move generation and a piece array for direct square lookups. Making a move updates both representations and the Zobrist position hash. Undo reverses the piece changes and restores the previous hash, castling rights, en passant square, and clocks from a stack. [Search loop](src/search.cpp#L464) · [Make and undo](src/move_making.cpp#L109)

The NNUE evaluator uses 768 piece-square inputs, 1,024 hidden units, and a single output score. The board maintains one first-layer accumulator for each side’s perspective. When a piece moves, the engine subtracts the weights for its old square and adds the weights for its new square in both accumulators. Castling, en passant, and promotions each update the features they affect. Undo reverses those updates so the next search branch starts with the original evaluation state. [NNUE implementation](src/nnue.hpp) · [Accumulator initialization](src/nnue.cpp)

For move-generation checks, the perft harness compares the number of legal move sequences at fixed depths against reference totals for six positions. It can also report counts by first move to help locate a mismatch. [Perft harness](src/perft.hpp)

## Benchmark results

These experiments were logged on earlier revisions of the engine.

- **Playing strength after introducing NNUE.** The NNUE version scored **60.3% over 462 games** against an earlier Red Bean build, with 225 wins, 107 draws, and 130 losses. The match used six search threads, a 128 MB transposition table, and a 10-second base time with a 0.5-second increment. [Match log](https://github.com/grigoryer/CoffeeChessEngine/blob/91b30a1e99818eabab69a7085f8487e5448cd806/profiling/sprt_testing.txt#L338-L347)
- **Transposition-table size.** In a fixed-depth run on the Kiwipete position, increasing the table from 2²⁰ to 2²⁴ buckets raised its hit rate from **4.81% to 4.94%**. Each bucket held four entries. The larger table searched slightly fewer nodes, and elapsed time rose from **36.49 s to 40.04 s**. [Benchmark log](https://github.com/grigoryer/CoffeeChessEngine/blob/91b30a1e99818eabab69a7085f8487e5448cd806/profiling/ttable_performance.txt#L74-L119) · [Table implementation](src/tt.cpp)

## Build and run locally

Build with CMake 4.1 or later and Clang. The current NNUE implementation uses ARM NEON intrinsics and targets ARM64.

```sh
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++
cmake --build build
```

Launch `./build/red_bean` in a terminal or select `build/red_bean` as the engine executable in your chess GUI. In the terminal, enter these commands one per line.

```text
uci
isready
position startpos
go depth 4
```

Wait for `bestmove`, then enter `quit` to exit.

The build includes the weights from `src/nnue_weights.cpp`. To replace them, put a little-endian 768 → 1024 → 1 network in `net.bin`, run `python3 scripts/embed_nnue.py`, and rebuild. [Weight conversion script](scripts/embed_nnue.py)
