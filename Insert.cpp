
#include "BTree.h"
#include <algorithm>

using namespace std;

namespace
{
    const int MAX_PAIRS = 5;
    const int MAX_DEPTH = 32;

    int getPairCount(const Node& node)
    {
        int count = 0;

        for (int i = 1; i < 11; i += 2)
        {
            if (node.value[i] == -1)
                break;

            count++;
        }

        return count;
    }

    int getMaximum(const Node& node)
    {
        int count = getPairCount(node);

        if (count == 0)
            return -1;

        return node.value[1 + 2 * (count - 1)];
    }

    void initializeNode(Node& node, int flag)
    {
        for (int i = 0; i < 11; i++)
            node.value[i] = -1;

        node.value[0] = flag;
    }
}

// Insert a key-reference pair while keeping the arrays sorted.
void addPair(int keys[], int refs[], int& count, int key, int ref)
{
    if (count >= 6)
        return;

    int position = count;

    while (position > 0 && keys[position - 1] > key)
    {
        keys[position] = keys[position - 1];
        refs[position] = refs[position - 1];
        position--;
    }

    keys[position] = key;
    refs[position] = ref;

    count++;
}

// Update the maximum key of each ancestor.
void updateMax(fstream& file, const int path[], int depth)
{
    if (!file.is_open() || path == nullptr || depth < 2)
        return;

    for (int level = depth - 1; level > 0; level--)
    {
        Node child;
        Node parent;

        file.clear();
        readNode(file, path[level], child);

        if (!file)
            return;

        file.clear();
        readNode(file, path[level - 1], parent);

        if (!file)
            return;

        int childMaximum = getMaximum(child);
        int parentCount = getPairCount(parent);
        int childPosition = -1;

        for (int i = 0; i < parentCount; i++)
        {
            if (parent.value[2 + 2 * i] == path[level])
            {
                childPosition = 1 + 2 * i;
                break;
            }
        }

        if (childPosition == -1)
            return;

        if (parent.value[childPosition] == childMaximum)
            break;

        parent.value[childPosition] = childMaximum;

        file.clear();
        writeNode(file, path[level - 1], parent);

        if (!file)
            return;
    }
}

// Insert a new record into the index file.
int InsertNewRecordAtIndex(String filename, int Key, int ByteOffset)
{
    if (Key == -1 || ByteOffset < 0)
        return -1;

    fstream file(filename, ios::in | ios::out | ios::binary);

    if (!file)
        return -1;

    int path[MAX_DEPTH];
    int depth = 0;

    int leafIndex = findLeaf(file, Key, path, depth);

    // A new index has node 1 on the free list until the first insert.
    if (leafIndex == -1 && depth == 0 && file)
    {
        Node header;
        readNode(file, 0, header);
        if (!file || header.value[1] != 1 || takeFreeNode(file) != 1)
            return -1;

        Node root;
        initializeNode(root, 0);
        root.value[1] = Key;
        root.value[2] = ByteOffset;
        writeNode(file, 1, root);
        return file ? 1 : -1;
    }

    if (leafIndex == -1 || depth < 1)
        return -1;

    Node leaf;

    file.clear();
    readNode(file, leafIndex, leaf);

    if (!file || leaf.value[0] != 0)
        return -1;

    int count = getPairCount(leaf);

    // Reject duplicate keys.
    for (int i = 0; i < count; i++)
    {
        if (leaf.value[1 + 2 * i] == Key)
            return -1;
    }

    // Case 1: Empty leaf or leaf with available space.
    if (count < MAX_PAIRS)
    {
        int keys[6];
        int refs[6];

        for (int i = 0; i < count; i++)
        {
            keys[i] = leaf.value[1 + 2 * i];
            refs[i] = leaf.value[2 + 2 * i];
        }

        addPair(keys, refs, count, Key, ByteOffset);

        initializeNode(leaf, 0);

        for (int i = 0; i < count; i++)
        {
            leaf.value[1 + 2 * i] = keys[i];
            leaf.value[2 + 2 * i] = refs[i];
        }

        file.clear();
        writeNode(file, leafIndex, leaf);

        if (!file)
            return -1;

        updateMax(file, path, depth);

        return leafIndex;
    }

    // Case 2: Leaf overflow. Prepare six sorted pairs.
    int keys[6];
    int refs[6];

    for (int i = 0; i < MAX_PAIRS; i++)
    {
        keys[i] = leaf.value[1 + 2 * i];
        refs[i] = leaf.value[2 + 2 * i];
    }

    int totalCount = MAX_PAIRS;

    addPair(keys, refs, totalCount, Key, ByteOffset);

    // Case 3: Try redistribution with a sibling.
    file.clear();

    if (redistribute(file, path, depth, keys, refs))
    {
        int newPath[MAX_DEPTH];
        int newDepth = 0;

        file.clear();

        return findLeaf(file, Key, newPath, newDepth);
    }

    // Case 4: Redistribution failed. Split the overflowing node.
    file.clear();

    int result = splitUp(file, path, depth, keys, refs, Key);

    return result;
}
