#include "ProcessManager.hpp"

#include <fstream>


const int RUN_SIZE = 32;

ProcessManager::ProcessManager() : thread(0) {}

ProcessManager::~ProcessManager() {
    if (this->thread != 0) {
        ProcessManager::JoinThread(this->thread, nullptr);
    }
}

int ProcessManager::CreateThread(pthread_t &thread, const pthread_attr_t *attr, void *(*start_routine)(void *), void *arg) {
    return pthread_create(&thread, attr, start_routine, arg);
}

int ProcessManager::JoinThread(pthread_t thread, void **retval) { return pthread_join(thread, retval); }

int ProcessManager::readFile(const std::string &filename, Array<int> &sp) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::invalid_argument("Bad file opening\n");
    }
    int tmp;
    while (file >> tmp) {
        sp.PushItem(tmp);
    }
    file.close();
    return sp.GetSize();
}

int GetMinRun(size_t n) {
    int r = 0;
    while (n >= RUN_SIZE) {
        r |= n & 1;
        n >>= 1;
    }
    return r + n;
}

void insertionSort(Array<int> &arr, int left, int right) {
    for (int i = left + 1; i <= right; i++) {
        int key = arr.GetItem(i);
        int j = i - 1;
        while (j >= left && arr.GetItem(j) > key) {
            arr.SetItem(j + 1, arr.GetItem(j));
            j--;
        }
        arr.SetItem(j + 1, key);
    }
}

void merge(Array<int> &arr, int l, int m, int r) {
    int len1 = m - l + 1, len2 = r - m;
    int *left = new int[len1];
    int *right = new int[len2];

    for (int i = 0; i < len1; i++)
        left[i] = arr.GetItem(l + i);
    for (int i = 0; i < len2; i++)
        right[i] = arr.GetItem(m + 1 + i);

    int i = 0, j = 0, k = l;
    while (i < len1 && j < len2) {
        if (left[i] <= right[j]) {
            arr.SetItem(k++, left[i++]);
        } else {
            arr.SetItem(k++, right[j++]);
        }
    }
    while (i < len1)
        arr.SetItem(k++, left[i++]);

    while (j < len2)
        arr.SetItem(k++, right[j++]);

    delete[] left;
    delete[] right;
}

void *sortChunk(void *arg) { // ф-я в потоках
    ThreadData *data = (ThreadData *)arg;
    Array<int> runStarts(0, 0);
    Array<int> runEnds(0, 0);

    int i = data->start;
    while (i <= data->end) {
        int runStart = i;
        int runEnd = i;

        if (i < data->end && data->arr->GetItem(i) <= data->arr->GetItem(i + 1)) {
            while (i < data->end && data->arr->GetItem(i) <= data->arr->GetItem(i + 1))
                i++;
        } else {
            while (i < data->end && data->arr->GetItem(i) >= data->arr->GetItem(i + 1))
                i++;
            int low = runStart;
            int high = i;
            while (low < high) {
                int temp = data->arr->GetItem(low);
                data->arr->SetItem(low, data->arr->GetItem(high));
                data->arr->SetItem(high, temp);
                low++;
                high--;
            }
        }
        runEnd = i;

        if (runEnd - runStart + 1 < data->minRun) {
            int nextEnd = std::min(runStart + data->minRun - 1, data->end);
            insertionSort(*data->arr, runStart, nextEnd);
            runEnd = nextEnd;
        }

        runStarts.PushItem(runStart);
        runEnds.PushItem(runEnd);
        i = runEnd + 1;
    }

    if (runStarts.GetSize() > 1) {
        Array<std::pair<int, int>> stack_runs(0, {0, 0});
        for (size_t idx = 0; idx < runStarts.GetSize(); ++idx) {
            stack_runs.PushItem({runStarts.GetItem(idx), runEnds.GetItem(idx)});
            while (stack_runs.GetSize() > 1) {
                std::pair<int, int> right = stack_runs.Back();
                stack_runs.PopItem();
                std::pair<int, int> left = stack_runs.Back();
                stack_runs.PopItem();
                merge(*data->arr, left.first, left.second, right.second);
                stack_runs.PushItem({left.first, right.second});
            }
        }
    }
    return nullptr;
}

void mergeChunks(Array<int> &arr, const Array<std::pair<int, int>> &chunks) {
    if (chunks.GetSize() <= 1)
        return;

    int current_merged_start = chunks.GetItem(0).first;
    int current_merged_end = chunks.GetItem(0).second;
    for (size_t i = 1; i < chunks.GetSize(); ++i) {
        int next_chunk_start = chunks.GetItem(i).first;
        int next_chunk_end = chunks.GetItem(i).second;
        merge(arr, current_merged_start, current_merged_end, next_chunk_end);
        current_merged_end = next_chunk_end;
    }
}

void ProcessManager::TimSortMultiThread(ProcessManager &thread_manager, Array<int> &arr, int max_threads) {
    int n = arr.GetSize();
    if (n == 0)
        return;
    max_threads = std::min(max_threads, n);

    int chunk_size = n / max_threads;
    if (chunk_size == 0)
        chunk_size = 1;
    int minRun = GetMinRun(chunk_size);

    Array<ThreadHandle> threads(0, ThreadHandle{});
    Array<ThreadData *> data_ptrs(0, nullptr);
    Array<std::pair<int, int>> chunks(0, {0, 0});

    for (int t = 0; t < max_threads; ++t) {
        int start = t * chunk_size;
        int end = (t == max_threads - 1) ? n - 1 : (t + 1) * chunk_size - 1;
        chunks.PushItem({start, end});

        ThreadData *td = new ThreadData;
        td->arr = &arr;
        td->start = start;
        td->end = end;
        td->minRun = minRun;
        data_ptrs.PushItem(td);

        ThreadHandle thread;
        thread_manager.CreateThread(thread, nullptr, sortChunk, td);
        threads.PushItem(thread);
    }
    for (size_t t = 0; t < threads.GetSize(); ++t) {
        thread_manager.JoinThread(threads.GetItem(t), nullptr);
        delete data_ptrs.GetItem(t);
    }
    mergeChunks(arr, chunks);
}