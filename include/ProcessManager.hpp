#pragma once

#include <pthread.h>

#include "Array.h"

typedef pthread_t ThreadHandle;

class ProcessManager {
public:
    ProcessManager();
    ~ProcessManager();
    static void TimSortMultiThread(ProcessManager &thread_manager, Array<int> &arr, int max_threads);
    static int readFile(const std::string &filename, Array<int> &arr);
    int CreateThread(ThreadHandle &thread, const pthread_attr_t *attr, void *(*start_routine)(void *), void *arg);
    int JoinThread(ThreadHandle thread, void **retval);

private:
    ThreadHandle thread;
};

struct ThreadData {
    Array<int> *arr;
    int start;
    int end;
    int minRun;
};
