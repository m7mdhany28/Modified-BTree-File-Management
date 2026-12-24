#include "BTree.h"
#include <iostream>
using namespace std;

int main()
{
    // Storage demo only. Each run replaces this test file.
    String filename = "demo.bin";
    CreateIndexFileFile(filename, 10);
    DisplayIndexFileContent(filename);
    return 0;
}
