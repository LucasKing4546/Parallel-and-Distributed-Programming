#include <chrono>
#include <climits>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

struct Node {
    int id, grade;
    Node* next;
};

Node resultsEnd = {INT_MAX, 0, nullptr};
Node results = {INT_MIN, 0, &resultsEnd};
Node bannedEnd = {INT_MAX, 0, nullptr};
Node banned = {INT_MIN, 0, &bannedEnd};

Node* find(Node& head, int id) {
    Node* prev = &head;
    while (prev->next->id < id)
        prev = prev->next;
    return prev;
}

void add(int id, int grade) {
    Node* prev = find(results, id);
    Node* curr = prev->next;
    if (grade == -1) {
        if (curr->id == id) {
            prev->next = curr->next;
            delete curr;
        }
        Node* b = find(banned, id);
        if (b->next->id != id)
            b->next = new Node{id, 0, b->next};
    } else if (find(banned, id)->next->id != id) {
        if (curr->id == id)
            curr->grade += grade;
        else
            prev->next = new Node{id, grade, curr};
    }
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
    for (Node* n = results.next; n != &resultsEnd; n = n->next)
        out << n->id << ' ' << n->grade / 10.0 << '\n';
    out.close();

    ofstream bad(argv[2]);
    for (Node* n = banned.next; n != &bannedEnd; n = n->next)
        bad << n->id << '\n';
    bad.close();

    auto t1 = chrono::high_resolution_clock::now();
    cout << chrono::duration<double, milli>(t1 - t0).count() << endl;
}
