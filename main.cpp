#include "BTree.h"
#include <iostream>
using namespace std;

int main()
{
    String filename = "index.bin";
    int choice, count, key, offset;

    while (true)
    {
        cout << "\n1 Create/reset   2 Insert   3 Search   4 Display   0 Exit\n";
        if (!(cin >> choice) || choice == 0)
            break;

        ifstream existing(filename, ios::binary);
        bool exists = existing.is_open();
        existing.close();

        if (choice == 1)
        {
            cout << "Number of records including the header? " << endl;
            if (!(cin >> count))
                break;
            if (exists)
            {
                char answer;
                cout << "Erase the existing index.bin? (y/n)" << endl;
                if (!(cin >> answer))
                    break;
                if (answer != 'y' && answer != 'Y')
                    continue;
            }
            CreateIndexFileFile(filename, count);
        }
        else if (!exists)
            cout << "Create the index first using option 1." << endl;
        else if (choice == 2)
        {
            cout << "Enter key and byte offset" << endl;
            if (!(cin >> key >> offset))
                break;
            cout << "Leaf index = " << InsertNewRecordAtIndex(filename, key, offset) << endl;
        }
        else if (choice == 3)
        {
            cout << "Enter key" << endl;
            if (!(cin >> key))
                break;
            cout << "Byte offset = " << SearchARecord(filename, key) << endl;
        }
        else if (choice == 4)
            DisplayIndexFileContent(filename);
        else
            cout << "Invalid choice." << endl;
    }
    return 0;
}
