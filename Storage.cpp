#include "BTree.h"
#include <iostream>
using namespace std;

void CreateIndexFileFile(String filename, int numberOfRecords)
{
    if (numberOfRecords < 2)
    {
        cout << "We need space for the header and the root." << endl;
        return;
    }

    fstream file(filename, ios::out | ios::binary | ios::trunc);
    if (!file)
    {
        cout << "Cannot create the index file." << endl;
        return;
    }

    Node node;
    for (int j = 0; j < 11; j++)
        node.value[j] = -1;

    // Row 0 points to the first free node. Each free node points to the next.
    for (int i = 0; i < numberOfRecords; i++)
    {
        if (i == numberOfRecords - 1)
            node.value[1] = -1;
        else
            node.value[1] = i + 1;

        file.write((char *)&node, sizeof(node));
    }
    file.close();
    if (!file)
        cout << "Error writing the index file." << endl;
}

void DisplayIndexFileContent(String filename)
{
    fstream file(filename, ios::in | ios::binary);
    if (!file)
    {
        cout << "Cannot open the index file." << endl;
        return;
    }

    Node node;
    while (file.read((char *)&node, sizeof(node)))
    {
        for (int j = 0; j < 11; j++)
            cout << node.value[j] << "\t";
        cout << endl;
    }
    file.close();
}

void readNode(fstream& file, int index, Node& node)
{
    file.seekg(index * sizeof(node), ios::beg);
    file.read((char *)&node, sizeof(node));
}

void writeNode(fstream& file, int index, const Node& node)
{
    file.seekp(index * sizeof(node), ios::beg);
    file.write((const char *)&node, sizeof(node));
}

int takeFreeNode(fstream& file)
{
    Node header, freeNode;
    readNode(file, 0, header);
    if (!file)
        return -1;

    int first = header.value[1];
    if (first == -1)
        return -1;

    readNode(file, first, freeNode);
    if (!file)
        return -1;

    // Remove the first node from the list. The caller fills it in.
    header.value[1] = freeNode.value[1];
    writeNode(file, 0, header);
    if (!file)
        return -1;

    return first;
}

bool hasSpace(fstream& file, int needed)
{
    if (needed <= 0)
        return true;

    Node node;
    readNode(file, 0, node);
    if (!file)
        return false;

    int next = node.value[1];
    for (int i = 0; i < needed; i++)
    {
        if (next == -1)
            return false;

        readNode(file, next, node);
        if (!file)
            return false;
        next = node.value[1];
    }
    return true;
}
