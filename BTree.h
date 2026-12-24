#ifndef BTREE_H
#define BTREE_H
#include <fstream>
#include <string>
using String = std::string;
struct Node { int value[11]; };

// Member 1
void CreateIndexFileFile(String filename, int numberOfRecords);
void DisplayIndexFileContent(String filename);
void readNode(std::fstream& file, int index, Node& node);
void writeNode(std::fstream& file, int index, const Node& node);
int takeFreeNode(std::fstream& file); // -1 if empty
bool hasSpace(std::fstream& file, int needed); // inspect free list without changing it

// Member 2. path includes root and leaf. depth is the number of entries.
int findLeaf(std::fstream& file, int key, int path[], int& depth);
int SearchARecord(String filename, int RecordID);

// Member 3. Temporary arrays hold up to six sorted pairs.
int InsertNewRecordAtIndex(String filename, int Key, int ByteOffset);
void addPair(int keys[], int refs[], int& count, int key, int ref);
void updateMax(std::fstream& file, const int path[], int depth);

// Member 4. Returns true if redistributed. Otherwise leaves file unchanged.
bool redistribute(std::fstream& file, const int path[], int depth,
                  const int keys[], const int refs[]);
void splitPairs(int flag, const int keys[], const int refs[], Node& left, Node& right);

// Member 5. Six pairs belong to the leaf at path[depth-1].
// Returns final leaf index for key or -1 on insufficient space.
int splitUp(std::fstream& file, const int path[], int depth,
            const int keys[], const int refs[], int key);
#endif
