# Modified B-Tree File Management

File Management and Processing · Assignment 2

Our C++ program will create and display a binary index, insert records and search by key. Deletion is outside our lab scope.

Run `./assignment` from the directory where you want to keep `index.bin`. Choose 1 to create a new file and enter 10 for the assignment. Confirming a reset erases the old index. On later runs go directly to 2 (insert), 3 (search) or 4 (display). Use 0 to exit.

Insert a unique key and a nonnegative byte offset. Key -1 marks unused space. Insert returns the leaf index and search returns the byte offset. Both use -1 for failure. M5-tests.txt records an earlier partial build.

## Team responsibilities

| Member | Branch | Files | Work |
|---|---|---|---|
| 1 | storage | Storage.cpp, main.cpp | Create and display the index, read and write nodes, manage free space and integrate the program |
| 2 | search | Search.cpp | Find the leaf, save the path and return the matching byte offset or -1 |
| 3 | insertion | Insert.cpp | Coordinate insertion, keep pairs sorted and update ancestor maxima |
| 4 | redistribution | Balance.cpp | Redistribute with siblings and divide six pairs into two groups of three |
| 5 | splitting | Split.cpp | Check available space, propagate splits and grow the root |

## Working together

1. Create your branch from the latest main. Edit your assigned files and coordinate any changes to BTree.h with Member 1.
2. Use simple arrays, structs and binary fstream operations. Node 0 tracks free space. Node 1 stays the root. Each node stores a flag and five pairs. Leaves store keys and data offsets. Internal nodes store child maxima and child indices.
3. Compile your file independently, for example with `g++ -std=c++11 -c Search.cpp`. Test with sample records. Keep temporary test drivers out of your commit.
4. Open a pull request into main with your test inputs, expected and actual results, and anything still untested. Member 1 will merge and run the assignment sequence.

## Build

```sh
g++ -std=c++11 main.cpp Storage.cpp Search.cpp Insert.cpp Balance.cpp Split.cpp -o assignment
```

Start with 10 records. Check the first root split at key 19, redistribution at 6 and root growth at 0. Reopen the index and search every inserted key and one missing key. For key 30, preserve the input offset 96 even though later assignment tables print 196.
