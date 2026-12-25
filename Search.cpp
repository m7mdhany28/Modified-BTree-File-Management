#include "BTree.h"
#include <iostream>
using namespace std;

const int maxDepth = 32;

int findLeaf(fstream& file, int key, int path[], int& depth)
{
    int index = 1;
    depth = 0;
    Node node;

    while (index > 0 && depth < maxDepth)
    {
        readNode(file, index, node);
        if (!file || node.value[0] == -1)
            return -1;

        path[depth] = index;
        depth++;
        if (node.value[0] == 0)
            return index;

        // If the key is too large, keep the last child for insertion.
        index = -1;
        for (int i = 1; i < 11 && node.value[i] != -1; i += 2)
        {
            index = node.value[i + 1];
            if (key <= node.value[i])
                break;
        }
    }
    return -1;
}

int SearchARecord(String filename, int RecordID)
{
    fstream file(filename, ios::in | ios::binary);
    if (!file)
        return -1;

    int path[maxDepth], depth;
    int leaf = findLeaf(file, RecordID, path, depth);
    if (leaf == -1)
        return -1;

    Node node;
    readNode(file, leaf, node);
    if (!file)
        return -1;

    for (int i = 1; i < 11 && node.value[i] != -1; i += 2)
    {
        if (node.value[i] == RecordID)
            return node.value[i + 1];
    }
    return -1;
}
