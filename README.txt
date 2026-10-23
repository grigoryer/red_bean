NNUE weights
============

The engine uses const weight and bias arrays in src/nnue_weights.cpp.
Building and running it does not require net.bin or Python.

After replacing net.bin with a newly trained network, regenerate the arrays:

    python3 scripts/embed_nnue.py

Then rebuild the engine:

    cmake -S . -B build
    cmake --build build

The converter expects a little-endian 768 -> 1024 -> 1 network in this order:
768 x 1024 int16 input weights, 1024 int16 accumulator biases,
1024 int16 output weights, and one int32 output bias.
Commit the regenerated src/nnue_weights.cpp alongside any network update.
