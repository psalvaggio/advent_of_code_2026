# Advent of Code 2026

My challenge for this year is to only get the answers via C++ compiler errors.

Some of these require upping the default thresholds on what `constexpr` can normally handle. The following flags are useful:

```bash
g++ -std=c++26 -fconstexpr-steps=1000000000 -fconstexpr-depth=25000 -fexperimental-new-constant-interpreter <filename>
```

<image src="done.png" />

## What I couldn't get to work

Day 9, Part 2:

I solved this with a somewhat-optimized backtracking algorithm, but it still
took 20-30 seconds to solve when compiled, the solution space was so large
that I would have needed a completely different algorithm to even get close
to a viable constexpr solution.

Day 10, Part 2:

I solved this one with A*, and the code is constexpr, but it was too slow to run
at compile time. I didn't really have any ideas on how to do this more
efficiently, the heuristic function for A* here has a ton of duplication, so it
wasn't a great fit.
