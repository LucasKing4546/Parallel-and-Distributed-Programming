#include <chrono>
#include <stdio.h>

void readDigits(FILE* f, int* left, unsigned char* d, int len) {
    for (int i = 0; i < len; i++) {
        char c = '0';
        if (*left > 0) {
            fscanf(f, " %c", &c);
            (*left)--;
        }
        d[i] = c - '0';
    }
}

int main(int argc, char** argv) {
    auto start_time = std::chrono::high_resolution_clock::now();
    int n1, n2;
    FILE* f1 = fopen("Numar1.txt", "r");
    FILE* f2 = fopen("Numar2.txt", "r");
    fscanf(f1, "%d", &n1);
    fscanf(f2, "%d", &n2);
    int n = n1 > n2 ? n1 : n2;

    unsigned char* a = new unsigned char[n];
    unsigned char* b = new unsigned char[n];
    unsigned char* c = new unsigned char[n];
    readDigits(f1, &n1, a, n);
    readDigits(f2, &n2, b, n);

    int carry = 0;
    for (int i = 0; i < n; i++) {
        int d = a[i] + b[i] + carry;
        c[i] = d % 10;
        carry = d / 10;
    }

    FILE* out = fopen(argv[1], "w");
    for (int i = 0; i < n; i++) fputc('0' + c[i], out);
    if (carry) fputc('1', out);
    fclose(out);

    auto end_time = std::chrono::high_resolution_clock::now();
    printf("%f\n", std::chrono::duration<double, std::milli>(end_time - start_time).count());
    return 0;
}
