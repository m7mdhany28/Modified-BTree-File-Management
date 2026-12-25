#include "BTree.h"
#include <iostream>
using namespace std;

namespace
{
    const int MAX_PAIRS = 5;

    void initializeNode(Node &node, int flag)
    {
        for (int i = 0; i < 11; ++i)
            node.value[i] = -1;

        node.value[0] = flag;
    }

    int pairCount(const Node &node)
    {
        int count = 0;

        for (int i = 1; i < 11; i += 2)
        {
            if (node.value[i] == -1)
                break;

            ++count;
        }

        return count;
    }

    bool readNodeSafely(fstream &file, int index, Node &node)
    {
        if (index < 0 || !file.is_open())
            return false;

        file.clear();
        readNode(file, index, node);
        return static_cast<bool>(file);
    }

    bool writeNodeSafely(fstream &file, int index, const Node &node)
    {
        if (index < 0 || !file.is_open())
            return false;

        file.clear();
        writeNode(file, index, node);
        return static_cast<bool>(file);
    }

    void fillNode(Node &node, int flag,
                  const int keys[], const int refs[], int count)
    {
        initializeNode(node, flag);

        for (int i = 0; i < count; ++i)
        {
            node.value[1 + 2 * i] = keys[i];
            node.value[2 + 2 * i] = refs[i];
        }
    }

    bool validSixPairs(const int keys[], const int refs[])
    {
        for (int i = 0; i < 6; ++i)
        {
            if (keys[i] == -1 || refs[i] == -1)
                return false;

            if (i > 0 && keys[i - 1] > keys[i])
                return false;
        }

        return true;
    }
}

// Redistribute six sorted pairs from an overflowing leaf to an adjacent
// sibling of the same parent. The left sibling is always tried first.
bool redistribute(fstream &file, const int path[], int depth,
                  const int keys[], const int refs[])
{
    // A root leaf has no siblings, so it must be handled by splitUp().
    if (!file.is_open() || path == 0 || depth < 2)
        return false;

    if (!validSixPairs(keys, refs))
        return false;

    const int currentIndex = path[depth - 1];
    const int parentIndex = path[depth - 2];

    if (currentIndex <= 0 || parentIndex <= 0)
        return false;

    Node currentNode;
    Node parentNode;

    if (!readNodeSafely(file, currentIndex, currentNode) ||
        !readNodeSafely(file, parentIndex, parentNode))
        return false;

    // This function is specifically for a full leaf and its leaf siblings.
    if (currentNode.value[0] != 0 || parentNode.value[0] != 1 ||
        pairCount(currentNode) != MAX_PAIRS)
        return false;

    // Locate the current child by its file index.
    // Do not assume that sibling node indices are consecutive.
    int currentSlot = -1;
    const int parentCount = pairCount(parentNode);

    if (parentCount == 0)
        return false;

    for (int i = 0; i < parentCount; ++i)
    {
        const int keyPosition = 1 + 2 * i;
        const int childPosition = keyPosition + 1;

        if (parentNode.value[childPosition] == currentIndex)
        {
            currentSlot = keyPosition;
            break;
        }
    }

    if (currentSlot == -1)
        return false;

    const int oldParentMaximum =
        parentNode.value[1 + 2 * (parentCount - 1)];

    // -------------------------------------------------------------
    // 1) Try the left sibling first.
    // -------------------------------------------------------------
    if (currentSlot > 1)
    {
        const int leftSlot = currentSlot - 2;
        const int leftIndex = parentNode.value[leftSlot + 1];
        Node leftNode;

        if (leftIndex > 0 && readNodeSafely(file, leftIndex, leftNode) &&
            leftNode.value[0] == 0)
        {
            const int leftCount = pairCount(leftNode);

            if (leftCount < MAX_PAIRS && leftCount > 0 &&
                leftNode.value[1 + 2 * (leftCount - 1)] < keys[0])
            {
                int leftKeys[MAX_PAIRS];
                int leftRefs[MAX_PAIRS];

                for (int i = 0; i < leftCount; ++i)
                {
                    leftKeys[i] = leftNode.value[1 + 2 * i];
                    leftRefs[i] = leftNode.value[2 + 2 * i];
                }

                // Move the smallest pair to the end of the left sibling.
                leftKeys[leftCount] = keys[0];
                leftRefs[leftCount] = refs[0];

                Node updatedLeft;
                Node updatedCurrent;
                Node updatedParent = parentNode;

                fillNode(updatedLeft, 0,
                         leftKeys, leftRefs, leftCount + 1);

                fillNode(updatedCurrent, 0,
                         keys + 1, refs + 1, 5);

                // Update the maximum keys of both children.
                updatedParent.value[leftSlot] = keys[0];
                updatedParent.value[currentSlot] = keys[5];

                const int newParentMaximum =
                    updatedParent.value[1 + 2 * (parentCount - 1)];

                if (!writeNodeSafely(file, leftIndex, updatedLeft) ||
                    !writeNodeSafely(file, currentIndex, updatedCurrent) ||
                    !writeNodeSafely(file, parentIndex, updatedParent))
                    return false;

                // Propagate an updated parent maximum to ancestors.
                if (newParentMaximum != oldParentMaximum && depth > 2)
                    updateMax(file, path, depth - 1);

                return true;
            }
        }
    }

    // -------------------------------------------------------------
    // 2) If the left sibling cannot accept a pair, try the right sibling.
    // -------------------------------------------------------------
    if (currentSlot + 2 < 1 + 2 * parentCount)
    {
        const int rightSlot = currentSlot + 2;
        const int rightIndex = parentNode.value[rightSlot + 1];
        Node rightNode;

        if (rightIndex > 0 && readNodeSafely(file, rightIndex, rightNode) &&
            rightNode.value[0] == 0)
        {
            const int rightCount = pairCount(rightNode);

            if (rightCount < MAX_PAIRS && rightCount > 0 &&
                keys[5] < rightNode.value[1])
            {
                int rightKeys[MAX_PAIRS];
                int rightRefs[MAX_PAIRS];

                // Move the largest pair to the beginning of the right sibling.
                rightKeys[0] = keys[5];
                rightRefs[0] = refs[5];

                for (int i = 0; i < rightCount; ++i)
                {
                    rightKeys[i + 1] = rightNode.value[1 + 2 * i];
                    rightRefs[i + 1] = rightNode.value[2 + 2 * i];
                }

                Node updatedRight;
                Node updatedCurrent;
                Node updatedParent = parentNode;

                fillNode(updatedCurrent, 0,
                         keys, refs, 5);

                fillNode(updatedRight, 0,
                         rightKeys, rightRefs, rightCount + 1);

                // Update the current leaf maximum.
                updatedParent.value[currentSlot] = keys[4];

                const int newParentMaximum =
                    updatedParent.value[1 + 2 * (parentCount - 1)];

                if (!writeNodeSafely(file, currentIndex, updatedCurrent) ||
                    !writeNodeSafely(file, rightIndex, updatedRight) ||
                    !writeNodeSafely(file, parentIndex, updatedParent))
                    return false;

                if (newParentMaximum != oldParentMaximum && depth > 2)
                    updateMax(file, path, depth - 1);

                return true;
            }
        }
    }

    // Neither adjacent sibling has room.
    // No node was written or changed.
    return false;
}

// Split six sorted pairs into two nodes containing three pairs each.
// This function performs no file I/O.
void splitPairs(int flag, const int keys[], const int refs[],
                Node &left, Node &right)
{
    initializeNode(left, flag);
    initializeNode(right, flag);

    for (int i = 0; i < 3; ++i)
    {
        left.value[1 + 2 * i] = keys[i];
        left.value[2 + 2 * i] = refs[i];

        right.value[1 + 2 * i] = keys[i + 3];
        right.value[2 + 2 * i] = refs[i + 3];
    }
}