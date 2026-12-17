#include <windows.h>
#include <iostream>
#include <cstdio>
#include <cstdlib>

using namespace std;

#define MAX_LOGS 1000

#define USE_CRITICAL_SECTION 1

struct LogRecord {
    DWORD threadID;
    int priority;
    DWORD time;
    char message[100];
};

LogRecord logs[MAX_LOGS];
int logCount = 0;
int counters[3] = { 0, 0, 0 };
CRITICAL_SECTION cs;
HANDLE hEvent;

DWORD WINAPI Logger(LPVOID param) {
    int number = *(int*)param;
    while (true)
    {
        if (WaitForSingleObject(hEvent, 0) == WAIT_OBJECT_0)
            break;
        LogRecord record;
        record.threadID = GetCurrentThreadId();
        record.priority = GetThreadPriority(GetCurrentThread());
        record.time = GetTickCount();
        sprintf_s(record.message, "Сообщение от логгера T%d", number + 1);
#if USE_CRITICAL_SECTION
        EnterCriticalSection(&cs);
#endif

        if (logCount < MAX_LOGS)
        {
            logs[logCount] = record;
            logCount++;
            counters[number]++;
        }
        else
        {
#if USE_CRITICAL_SECTION
            LeaveCriticalSection(&cs);
#endif
            break;
        }
#if USE_CRITICAL_SECTION
        LeaveCriticalSection(&cs);
#endif
        Sleep(50 + rand() % 100);
    }
    return 0;
}

DWORD WINAPI Observer(LPVOID param) {
    while (WaitForSingleObject(hEvent, 0) != WAIT_OBJECT_0) {
        int count;
        LogRecord lastLogs[5];

#if USE_CRITICAL_SECTION
        EnterCriticalSection(&cs);
        count = logCount;
        int start = count - 5;
        if (start < 0)
            start = 0;
        int j = 0;
        for (int i = start; i < count; i++) {
            lastLogs[j] = logs[i];
            j++;
        }
        LeaveCriticalSection(&cs);

#else
        count = logCount;
        int start = count - 5;
        if (start < 0)
            start = 0;
        int j = 0;
        for (int i = start; i < count && j < 5; i++) {
            lastLogs[j] = logs[i];
            j++;
        }

#endif
        cout << "\n========== ЖУРНАЛ ==========\n";
        for (int i = 0; i < 5 && i < count; i++) {
            cout << "ID потока: " << lastLogs[i].threadID;
            cout << " | Приоритет: " << lastLogs[i].priority;
            cout << " | Время: " << lastLogs[i].time;
            cout << " | Запись: " << lastLogs[i].message << endl;
        }
        cout << "============================\n";
        Sleep(500);
    }
    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");
#if USE_CRITICAL_SECTION
    InitializeCriticalSection(&cs);
#endif
    hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (hEvent == NULL) {
        cout << "Ошибка создания события!\n";
#if USE_CRITICAL_SECTION
        DeleteCriticalSection(&cs);
#endif
        return 1;
    }
    int n1 = 0;
    int n2 = 1;
    int n3 = 2;
    HANDLE T1 = CreateThread(NULL, 0, Logger, &n1, CREATE_SUSPENDED, NULL);
    HANDLE T2 = CreateThread(NULL, 0, Logger, &n2, CREATE_SUSPENDED, NULL);
    HANDLE T3 = CreateThread(NULL, 0, Logger, &n3, CREATE_SUSPENDED, NULL);
    HANDLE T4 = CreateThread(NULL, 0, Observer, NULL, CREATE_SUSPENDED, NULL);
    if (T1 == NULL || T2 == NULL || T3 == NULL || T4 == NULL) {
        cout << "Ошибка создания потоков!\n";
        SetEvent(hEvent);
        HANDLE threads[] = { T1, T2, T3, T4 };
        for (HANDLE h : threads) {
            if (h != NULL) {
                ResumeThread(h);
                WaitForSingleObject(h, INFINITE);
                CloseHandle(h);
            }
        }
        CloseHandle(hEvent);
#if USE_CRITICAL_SECTION
        DeleteCriticalSection(&cs);
#endif
        return 1;
    }
    SetThreadPriority(T1, THREAD_PRIORITY_HIGHEST);
    SetThreadPriority(T2, THREAD_PRIORITY_NORMAL);
    SetThreadPriority(T3, THREAD_PRIORITY_BELOW_NORMAL);
    SetThreadPriority(T4, THREAD_PRIORITY_LOWEST);
    ResumeThread(T1);
    ResumeThread(T2);
    ResumeThread(T3);
    ResumeThread(T4);
    cout << "Потоки запущены!\n";
#if USE_CRITICAL_SECTION
    cout << "Режим: С критическими секциями\n";
#else
    cout << "Режим: Без критических секций\n";
#endif
    WaitForSingleObject(T1, INFINITE);
    WaitForSingleObject(T2, INFINITE);
    WaitForSingleObject(T3, INFINITE);
    SetEvent(hEvent);
    WaitForSingleObject(T4, INFINITE);
    CloseHandle(T1);
    CloseHandle(T2);
    CloseHandle(T3);
    CloseHandle(T4);
    cout << "\n========== РЕЗУЛЬТАТ ==========\n";
    cout << "T1: " << counters[0] << endl;
    cout << "T2: " << counters[1] << endl;
    cout << "T3: " << counters[2] << endl;
    cout << "Всего: " << counters[0] + counters[1] + counters[2] << endl;
    cout << "Записей в журнале: " << logCount << endl;
    cout << "=============================\n";
    CloseHandle(hEvent);
#if USE_CRITICAL_SECTION
    DeleteCriticalSection(&cs);
#endif
    system("pause");
    return 0;
}