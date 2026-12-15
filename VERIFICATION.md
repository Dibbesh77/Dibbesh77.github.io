# CS 499 Verification Summary

## Java / Spring Boot
Earlier Maven Surefire reports from the enhanced project: HashControllerTests (8), HashServiceTests (10), application startup (1); 19 passed, no failures or errors. The final review environment did not have Maven, so this check is based on the saved reports rather than a newly executed build.

## C++ / ABCU Advising
Compiled with `g++ -std=c++17 -O2 -Wall -Wextra -pedantic ABCU_Advising_Program.cpp -o abcu`, and `./abcu --self-test` reported `16/16 passed`. Sorting of input and missing/circular prerequisite handling are covered in the self-test mode.

## Python / MongoDB
`python -m unittest discover -s tests -v` reported 11 passing tests. The isolated suite uses a test collection without requiring MongoDB. The dashboard was previously tested on a Mac with a running database and three fictional records; this review did not repeat full-dataset testing.

## Scope
This portfolio does not claim production readiness or confirm a fresh end-to-end MongoDB deployment. The public video and portfolio links must be checked after publishing.
