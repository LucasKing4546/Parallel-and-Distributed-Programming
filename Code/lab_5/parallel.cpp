#include <chrono>
#include <climits>
#include <condition_variable>
#include <fstream>
#include <iostream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>
using namespace std;

struct Node {
    int id, grade;
    Node* next;
    mutex m; 
};

Node resultsEnd = {INT_MAX, 0, nullptr};
Node results = {INT_MIN, 0, &resultsEnd};
Node bannedEnd = {INT_MAX, 0, nullptr};
Node banned = {INT_MIN, 0, &bannedEnd};

queue<pair<int, int>> q;   
size_t maxSize;
mutex qMtx;
condition_variable notFull, notEmpty;

struct Position {
    Node *prev, *curr;
    unique_lock<mutex> prevLock, currLock;
};

Position find(Node& head, int id) {
    Position p;
    p.prev = &head;
    p.prevLock = unique_lock(p.prev->m);
    p.curr = p.prev->next;
    p.currLock = unique_lock(p.curr->m);
    while (p.curr->id < id) {
        p.prev = p.curr;
        p.prevLock = move(p.currLock);   // unlocks the old prev
        p.curr = p.curr->next;
        p.currLock = unique_lock(p.curr->m);
    }
    return p;
}

void add(int id, int grade) {
    Position p = find(results, id);
    if (grade == -1) {
        if (p.curr->id == id) {
            p.prev->next = p.curr->next;
            p.currLock.unlock();
            delete p.curr;
        }
        Position b = find(banned, id);
        if (b.curr->id != id)
            b.prev->next = new Node{id, 0, b.curr};
    } else if (find(banned, id).curr->id != id) {
        if (p.curr->id == id)
            p.curr->grade += grade;
        else
            p.prev->next = new Node{id, grade, p.curr};
    }
}

void put(int id, int grade) {
    unique_lock lock(qMtx);
    notFull.wait(lock, [] { return q.size() < maxSize; });
    q.push({id, grade});
    notEmpty.notify_one();
}

pair<int, int> take() {
    unique_lock lock(qMtx);
    notEmpty.wait(lock, [] { return !q.empty(); });
    pair<int, int> x = q.front();
    q.pop();
    notFull.notify_one();
    return x;
}

void reader(int r, int pr) {
    for (int k = r + 1; k <= 10; k += pr) {
        ifstream in("project" + to_string(k) + ".txt");
        int id, grade;
        while (in >> id >> grade)
            put(id, grade);
    }
}

void worker() {
    while (true) {
        pair<int, int> x = take();
        if (x.first == -1)   // end marker: ID -1 (a ban is GRADE -1)
            return;
        add(x.first, x.second);
    }
}

int main(int, char** argv) {
    auto t0 = chrono::high_resolution_clock::now();
    int pr = atoi(argv[3]);
    int pw = atoi(argv[4]);
    maxSize = atoi(argv[5]);

    vector<thread> readers, workers;
    for (int i = 0; i < pw; i++)
        workers.emplace_back(worker);
    for (int r = 1; r < pr; r++)
        readers.emplace_back(reader, r, pr);
    reader(0, pr);
    for (auto& t : readers) t.join();

    for (int i = 0; i < pw; i++)
        put(-1, 0);
    for (auto& t : workers) t.join();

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
