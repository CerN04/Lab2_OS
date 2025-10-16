#pragma once

#include <system_error>

template <typename T> class Array {
private:
    size_t size;
    T *data;
    size_t capacity;

public:
    Array();
    Array(const size_t &n, T t = T{});
    Array(const std::initializer_list<T> &t);

    Array(const Array &other);
    Array(Array &&other) noexcept;
    ~Array() noexcept;

    void Resize(size_t new_size);
    T GetItem(size_t i) const;
    T &GetItemRef(size_t i);
    void SetItem(size_t index, T value);
    void PushItem(T t);
    void PopItem();
    T Back() const;
    size_t GetSize() const;
};
