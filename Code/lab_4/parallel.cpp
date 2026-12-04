#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <queue>
#include <semaphore>
#include <string>
#include <thread>
#include <vector>
using namespace std;

struct Node {
    int id, grade;
    Node* next;
};

Node head = {0, 0, nullptr}; 
mutex listMtx;

queue<pair<int, int>> q;          
binary_semaphore qMtx(1);         
counting_semaphore<> qCount(0);   

void add(int id, int grade) {
    unique_lock<mutex> lock(listMtx);
    Node* prev = &head;
    while (prev->next != nullptr && prev->next->id < id)
        prev = prev->next;
    if (prev->next != nullptr && prev->next->id == id)
        prev->next->grade += grade;
    else
        prev->next = new Node{id, grade, prev->next};
}

void put(int id, int grade) {
    qMtx.acquire();
    q.push({id, grade});
    qMtx.release();
    qCount.release();
}

pair<int, int> take() {
    qCount.acquire(); 
    qMtx.acquire();
    pair<int, int> x = q.front();
    q.pop();
    qMtx.release();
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
        if (x.first == -1) 
            return;
        add(x.first, x.second);
    }
}

int main(int, char** argv) {
    auto t0 = chrono::high_resolution_clock::now();
    int p = atoi(argv[2]);
    int pr = atoi(argv[3]);
    int pw = p - pr;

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
    for (Node* n = head.next; n != nullptr; n = n->next)
        out << n->id << ' ' << n->grade / 10.0 << '\n';
    out.close();

    auto t1 = chrono::high_resolution_clock::now();
    cout << chrono::duration<double, milli>(t1 - t0).count() << endl;
}
