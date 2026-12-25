#include "BTree.h"

// The leaf already has six pending pairs. Every full parent will overflow too.
static int nodesNeeded(std::fstream& file, const int path[], int depth)
{
    int needed = 0;
    for (int level = depth - 1; level >= 0; --level)
    {
        if (level == 0)
            return needed + 2; // Root stays at 1, so both children need space.

        ++needed; // Reuse the old node for the left half.
        Node parent;
        readNode(file, path[level - 1], parent);
        if (!file)
            return -1;
        if (parent.value[9] == -1) // The fifth key slot is empty.
            break;
    }
    return needed;
}

int splitUp(std::fstream& file, const int path[], int depth,
            const int keys[], const int refs[], int key)
{
    if (depth < 1 || path[0] != 1)
        return -1;

    // Check the entire cascade before takeFreeNode changes the header.
    int needed = nodesNeeded(file, path, depth);
    if (needed < 0 || !hasSpace(file, needed))
        return -1;

    int parentKeys[6], parentRefs[6];
    int flag = 0; // Start at a leaf. All higher levels are internal.

    for (int level = depth - 1; level >= 0; --level)
    {
        Node left, right;
        splitPairs(flag, keys, refs, left, right);
        // Each half has three pairs, so its last key is at position 5.
        int leftMax = left.value[5];
        int rightMax = right.value[5];

        int leftIndex = (level == 0) ? takeFreeNode(file) : path[level];
        if (leftIndex == -1)
            return -1;
        int rightIndex = takeFreeNode(file);
        if (rightIndex == -1)
            return -1;

        writeNode(file, leftIndex, left);
        writeNode(file, rightIndex, right);
        if (!file)
            return -1;

        if (level == 0)
        {
            Node root = {{1, leftMax, leftIndex, rightMax, rightIndex,
                          -1, -1, -1, -1, -1, -1}};
            writeNode(file, 1, root);
            break;
        }

        Node parent;
        readNode(file, path[level - 1], parent);
        if (!file)
            return -1;

        // Replace the old child's maximum and insert its new sibling.
        int count = 0;
        for (int i = 1; i < 11 && parent.value[i] != -1; i += 2)
        {
            parentRefs[count] = parent.value[i + 1];
            parentKeys[count] = (parentRefs[count] == leftIndex)
                              ? leftMax : parent.value[i];
            ++count;
        }
        addPair(parentKeys, parentRefs, count, rightMax, rightIndex);

        if (count <= 5)
        {
            for (int i = 0; i < count; ++i)
            {
                parent.value[1 + 2 * i] = parentKeys[i];
                parent.value[2 + 2 * i] = parentRefs[i];
            }
            writeNode(file, path[level - 1], parent);
            if (file && level > 1)
                updateMax(file, path, level); // Path now ends at the parent.
            break;
        }

        // Six pairs cannot fit on disk. Split them on the next iteration.
        keys = parentKeys;
        refs = parentRefs;
        flag = 1;
    }

    if (!file)
        return -1;
    // The key may have moved. Use the same path limit as Search.cpp.
    int newPath[32], newDepth = 0;
    return findLeaf(file, key, newPath, newDepth);
}
