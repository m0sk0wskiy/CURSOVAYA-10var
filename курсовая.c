#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define MAX_EVENTS 100
#define ARCHIVE_FILL_RATIO 0.90
#define TIME_LIMIT_MINUTES 60

typedef struct {
    int h;
    int m;
    char node[64];
    int requests;
    int errors;
} Event;

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    return 0;
}
int toMinutes(int h, int m) {
    return h * 60 + m;
}

int getTimeDiff(Event first, Event current) {
    int t1 = toMinutes(first.h, first.m);
    int t2 = toMinutes(current.h, current.m);
    if (t2 >= t1) {
        return t2 - t1;
    }
    return (1440 - t1) + t2;
}

