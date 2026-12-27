#ifndef PROXY_ARCHIVE_H
#define PROXY_ARCHIVE_H

#include <stdio.h>

#define MAX_EVENTS 100
#define ARCHIVE_FILL_RATIO 0.90 // Заполнение буфера на 90%
#define TIME_LIMIT_MINUTES 60   // Интервал архивации 60 минут

// Структура Event (5 полей согласно варианту 10)
typedef struct {
    int h;
    int m;
    char node[64];
    int requests;
    int errors;
} Event;

// Объявления (прототипы) функций, используемых в программе
int toMinutes(int h, int m);
int getTimeDiff(Event first, Event current);
int readEvent(FILE* in, Event* ev);
int shouldArchive(const Event buffer[], int count, int maxEvents);
int isDuplicate(Event a, Event b);
int filterDuplicates(const Event buffer[], int count, Event archiveBuffer[]);
int writeArchive(const char* filename, const Event archiveBuffer[], int archiveCount);
void processBuffer(Event buffer[], int* count, const char* archiveFile,
    int* totalBeforeFilter, int* totalDuplicates, int* totalArchived);
void ensureInputFileExists(const char* filename);

#endif // PROXY_ARCHIVE_H
