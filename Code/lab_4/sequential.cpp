#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

struct Node {
    int id, grade;
    Node* next;
};

Node head = {0, 0, nullptr}; 

void add(int id, int grade) {
    Node* prev = &head;
    while (prev->next != nullptr && prev->next->id < id)
        prev = prev->next;
    if (prev->next != nullptr && prev->next->id == id)
        prev->next->grade += grade;
    else
        prev->next = new Node{id, grade, prev->next};
}

int main(int, char** argv) {
    auto t0 = chrono::high_resolution_clock::now();

    for (int k = 1; k <= 10; k++) {
        ifstream in("project" + to_string(k) + ".txt");
        int id, grade;
        while (in >> id >> grade)
            add(id, grade);
    }

    ofstream out(argv[1]);
    for (Node* n = head.next; n != nullptr; n = n->next)
        out << n->id << ' ' << n->grade / 10.0 << '\n';
    out.close();

    auto t1 = chrono::high_resolution_clock::now();
    cout << chrono::duration<double, milli>(t1 - t0).count() << endl;
}
