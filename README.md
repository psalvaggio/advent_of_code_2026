# Advent of Code 2026

My challenge for this year is to only get the answers via C++ compiler errors.

Some of these require upping the default thresholds on what `constexpr` can normally handle. The following flags are useful:

```bash
g++ -std=c++26 -fconstexpr-steps=1000000000 -fconstexpr-depth=25000 -fexperimental-new-constant-interpreter <filename>
```
