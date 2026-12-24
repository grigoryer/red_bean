# Red Bean
 
**[Play RedBeanTree on Lichess](https://lichess.org/@/RedBeanTree)** (reached 2,503 Rapid on October 22, 2026)
 
A C++17 UCI chess engine with a multithreaded alpha-beta search and an NNUE evaluation. It currently requires an ARM64 CPU, because the network code uses NEON.
 
## Features
 
**Board**
- Bitboards with magic lookup for sliding pieces
- Zobrist hashing and repetition detection
 
**Search**
- Iterative deepening, aspiration windows, principal variation search, quiescence
- Null move, reverse futility, futility, late move and delta pruning
- Late move reductions and check extensions
- Move ordering by hash move, MVV-LVA, static exchange evaluation, killers, history and continuation history
- Lazy SMP with a lockless shared transposition table and move voting
 
**Evaluation**
- 768 → 1024 → 1 quantized network, one accumulator per side
- Incremental updates and NEON inference
 
## Build
 
Needs CMake 4.1 or later and Clang.
 
```sh
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++
cmake --build build
```
 
Run `./build/red_bean` in a terminal, or add it to a chess GUI. A quick check:
 
```text
uci
isready
position startpos
go depth 4
```
 
Wait for `bestmove`, then enter `quit`. `Hash` and `Threads` can be changed with `setoption`.
 
### NNUE weights
 
The weights are compiled in from `src/nnue_weights.cpp`, so building and running need neither `net.bin` nor Python. To use your own network, replace `net.bin`, regenerate the source file and rebuild:
 
```sh
python3 scripts/embed_nnue.py
cmake --build build
```
 
`net.bin` must be a little-endian 768 → 1024 → 1 network, stored in this order:
 
1. 768 × 1024 `int16` input weights
2. 1024 `int16` accumulator biases
3. 1024 `int16` output weights
4. One `int32` output bias
 
Commit the regenerated `src/nnue_weights.cpp` with any network update.
 
## Testing
 
Changes are tested with SPRT matches against the previous build. Results below are from earlier revisions, mostly at 10s + 0.1s. The [full log](https://github.com/grigoryer/red_bean/blob/91b30a1/profiling/sprt_testing.txt) includes failed and inconclusive runs.
 
| Change | Elo gain |
|---|---|
| NNUE over handcrafted evaluation (10s + 0.5s, 6 threads) | +72.5 ± 27.2 |
| Late move reductions | +113.2 ± 30.4 |
| Reverse futility pruning | +88.2 ± 28.1 |
| Lazy SMP, 3 threads over 1 | +85.8 ± 27.9 |
| Null move pruning | +47.0 ± 20.7 |
| Static exchange evaluation | +44.0 ± 20.2 |
| Futility pruning | +39.7 ± 19.0 |
| Late move pruning | +36.5 ± 18.4 |
| Lazy SMP, 6 threads over 3 | +36.0 ± 17.1 |
 
Move generation is checked with [perft](src/perft.hpp) against reference totals for six positions.
 
A separate [transposition table experiment](https://github.com/grigoryer/red_bean/blob/91b30a1/profiling/ttable_performance.txt) found that 16 times more buckets raised the hit rate only from 4.81% to 4.94%, while the run slowed from 36.49 s to 40.04 s.
 
