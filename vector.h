#pragma once

#include "raw_memory.h"

#include <memory>
#include <type_traits>
#include <algorithm>
#include <iterator>

template <typename T>
class Vector {
public:
    using iterator = T*;
    using const_iterator = const T*;

	Vector() = default;

    explicit Vector(size_t size) :
        size_(size),
        data_(size) {
        std::uninitialized_value_construct_n(begin(), size);
    }

    Vector(const Vector<T> &other) :
        size_(other.size_),
        data_(other.size_) {
        std::uninitialized_copy_n(other.begin(), other.size_, begin());
    }
    
    Vector(Vector<T> &&other) noexcept {
        Swap(other);
    }

    Vector<T> & operator=(const Vector<T> &right) {
        if (this != &right) {
            if (right.size_ > data_.Capacity()) {
                Vector<T> temp(right);
                Swap(temp);
            } else {
                CopyFrom(right);
            }
        }

        return *this;
    }

    Vector<T> & operator=(Vector<T> &&right) noexcept {
        if (this != &right) {
            Swap(right);
        }

        return *this;
    }

    ~Vector() {
        std::destroy_n(begin(), size_);
    }

    void Reserve(size_t capacity) {
        if (capacity <= data_.Capacity()) {
            return;
        }

        RawMemory<T> data(capacity);

        if constexpr (std::is_nothrow_move_constructible<T>::value || !std::is_copy_constructible<T>::value) {
            std::uninitialized_move_n(begin(), size_, data.GetAddress());
        } else {
            std::uninitialized_copy_n(begin(), size_, data.GetAddress());
        }

        std::destroy_n(begin(), size_);
        data_.Swap(data);
    }

    void Resize(size_t size) {
        if (size < size_) {
            std::destroy(begin() + size, begin() + size_);
        } else if (size > size_) {
            Reserve(size);
            std::uninitialized_value_construct(begin() + size_, begin() + size);
        }

        size_ = size;
    }

    template <typename ...Args>
    T & EmplaceBack(Args &&...args) {
        if (size_ == data_.Capacity()) {
            size_t choosed_size = data_.Capacity() == 0 ? 1 : data_.Capacity() * 2;

            RawMemory<T> data(choosed_size);
            new(data.GetAddress() + size_) T(std::forward<Args>(args)...);

            if constexpr (std::is_nothrow_move_constructible<T>::value || !std::is_copy_constructible<T>::value) {
                try {
                    std::uninitialized_move_n(begin(), size_, data.GetAddress());
                } catch (...) {
                    (data.GetAddress() + size_)->~T();
                    throw;
                }
            } else {
                try {
                    std::uninitialized_copy_n(begin(), size_, data.GetAddress());
                } catch (...) {
                    (data.GetAddress() + size_)->~T();
                    throw;
                }
            }

            std::destroy_n(begin(), size_);
            data_.Swap(data);
        } else {
            new(begin() + size_) T(std::forward<Args>(args)...);
        }

        ++size_;
        return *(end() - 1);
    }

    void PushBack(const T &value) {
        EmplaceBack(value);
    }

    void PushBack(T &&value) {
        EmplaceBack(std::move(value));
    }

    void PopBack() {
        assert(size_ != 0);
        (end() - 1)->~T();
        --size_;
    }

    template <typename ...Args>
    iterator Emplace(const_iterator pos, Args &&...args) {
        assert((std::distance(cbegin(), pos) >= 0) && (std::distance(pos, cend()) >= 0));

        if (pos == cend()) {
            EmplaceBack(std::forward<Args>(args)...);
            return end() - 1;
        }
        
        auto distance = std::distance(cbegin(), pos);

        if (size_ == data_.Capacity()) {
            size_t choosed_size = data_.Capacity() == 0 ? 1 : data_.Capacity() * 2;

            RawMemory<T> data(choosed_size);
            new(data.GetAddress() + distance) T(std::forward<Args>(args)...);

            if constexpr (std::is_nothrow_move_constructible<T>::value || !std::is_copy_constructible<T>::value) {
                try {
                    std::uninitialized_move_n(begin(), distance, data.GetAddress());
                } catch (...) {
                    (data.GetAddress() + distance)->~T();
                    throw;
                }

                try {
                    std::uninitialized_move(begin() + distance, end(), data.GetAddress() + distance + 1);
                } catch (...) {
                    std::destroy_n(data.GetAddress(), distance);
                    throw;
                }
            } else {
                try {
                    std::uninitialized_copy_n(begin(), distance, data.GetAddress());
                } catch (...) {
                    (data.GetAddress() + distance)->~T();
                    throw;
                }

                try {
                    std::uninitialized_copy(begin() + distance, end(), data.GetAddress() + distance + 1);
                } catch (...) {
                    std::destroy_n(data.GetAddress(), distance);
                    throw;
                }
            }

            std::destroy_n(begin(), size_);
            data_.Swap(data);
        } else {
            T temp(std::forward<Args>(args)...);

            if constexpr (std::is_nothrow_move_constructible<T>::value || !std::is_copy_constructible<T>::value) {
                new(end()) T(std::move(*(end() - 1)));

                try {
                    if (std::distance(begin() + distance, end() - 1) > 0) {
                        std::move_backward(begin() + distance, end() - 1, end());
                    }
                } catch (...) {
                    (end())->~T();
                    throw;
                }

                *(begin() + distance) = std::move(temp);
            } else {
                new(end()) T(*(end() - 1));

                try {
                    if (std::distance(begin() + distance, end() - 1) > 0) {
                        std::copy_backward(begin() + distance, end() - 1, end());
                    }
                } catch (...) {
                    (end())->~T();
                    throw;
                }

                *(begin() + distance) = temp;
            }
        }

        ++size_;
        return begin() + distance;
    }

    iterator Insert(const_iterator pos, const T &value) {
        return Emplace(pos, value);
    }

    iterator Insert(const_iterator pos, T &&value) {
        return Emplace(pos, std::move(value));
    }

    iterator Erase(const_iterator pos) {
        assert((std::distance(cbegin(), pos) >= 0) && (std::distance(pos, cend()) > 0));

        if (pos == cend() - 1) {
            PopBack();
            return end();
        }
        
        auto distance = std::distance(cbegin(), pos);

        if constexpr (std::is_nothrow_move_constructible<T>::value || !std::is_copy_constructible<T>::value) {
            std::move(begin() + distance + 1, end(), begin() + distance);
        } else {
            std::copy(begin() + distance + 1, end(), begin() + distance);
        }

        (end() - 1)->~T();
        --size_;
        return begin() + distance;
    }

    size_t Size() const noexcept {
        return size_;
    }

    size_t Capacity() const noexcept {
        return data_.Capacity();
    }

    const T & operator[](size_t index) const noexcept {
        return const_cast<Vector<T> &>(*this)[index];
    }

    T & operator[](size_t index) noexcept {
        assert(index < size_);
        return data_[index];
    }

    void Swap(Vector<T> &other) noexcept {
        std::swap(size_, other.size_);
        data_.Swap(other.data_);
    }

    iterator begin() noexcept {
        return data_.GetAddress();
    }

    iterator end() noexcept {
        return data_.GetAddress() + size_;
    }

    const_iterator cbegin() const noexcept {
        return data_.GetAddress();
    }

    const_iterator cend() const noexcept {
        return data_.GetAddress() + size_;
    }

    const_iterator begin() const noexcept {
        return cbegin();
    }

    const_iterator end() const noexcept {
        return cend();
    }

private:
	size_t size_ = 0;
	RawMemory<T> data_;

    void CopyFrom(const Vector<T> &right) {
        std::copy_n(right.begin(), std::min(size_, right.size_), begin());

        if (size_ >= right.size_) {
            std::destroy(begin() + right.size_, begin() + size_);
        } else {
            std::uninitialized_copy(right.begin() + size_, right.begin() + right.size_, begin() + size_);
        }

        size_ = right.size_;
    }
};
