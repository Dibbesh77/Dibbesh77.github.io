# ABCU Advising Assistance — CS 499 Milestone Three

This is an enhancement of my CS 300 C++ course planner. The original source is in `01_Original_CS300` and the enhanced code is in `02_Enhanced_CS499`.

## What changed
- Replaced an unbalanced binary search tree with `std::map` for ordered course storage.
- Added checks for duplicate courses, missing prerequisites, and circular prerequisites (DFS).
- Added basic CSV quoted-field handling and protected previously loaded data from invalid files.
- Kept the same menu features: load courses, list courses, and look up prerequisites.
- Added built-in self-tests and a comparison benchmark for the original BST approach and the map.

## Build and test
A C++17 compiler is required. In a terminal opened in the `02_Enhanced_CS499` folder:

```
g++ -std=c++17 -O2 -Wall -Wextra -pedantic ABCU_Advising_Program.cpp -o abcu_program
./abcu_program --self-test
./abcu_program --benchmark
./abcu_program
```

On Windows, after installing a C++ compiler such as MinGW-w64, use `abcu_program.exe` instead of `./abcu_program`. Alternatively, compile with a Visual Studio Developer Command Prompt: `cl /EHsc /std:c++17 ABCU_Advising_Program.cpp`. Then run `ABCU_Advising_Program.exe --self-test`.

For the interactive program, choose **1** and enter `sample_courses.csv`, then use menu options **2** and **3**.

## Validation notes
On the preparation environment, the enhanced program compiled using g++ (C++17), passed 16/16 built-in tests, and completed its benchmark. Timing values depend on the computer and compiler. The original project source is included for comparison.
