#pragma once

#include <cassert>
#include <cstddef>
#include <new>
#include <utility>

template <typename T>
class RawMemory {
public:
	RawMemory() = default;

	explicit RawMemory(size_t capacity) :
		capacity_(capacity) {
        if (capacity) {
            data_ = static_cast<T *>(operator new(sizeof(T) * capacity));
        }
	}

	RawMemory(const RawMemory<T> &) = delete;

	RawMemory(RawMemory<T> &&other) noexcept :
		capacity_(other.capacity_),
		data_(std::exchange(other.data_, nullptr)) {
	}

	RawMemory<T> & operator=(const RawMemory<T> &) = delete;

	RawMemory<T> & operator=(RawMemory<T> &&right) noexcept {
		if (this != &right) {
			Swap(right);
		}

		return *this;
	}

	~RawMemory() {
		operator delete(data_);
	}

    const T & operator[](size_t index) const noexcept {
        return const_cast<RawMemory<T> &>(*this)[index];
    }

    T & operator[](size_t index) noexcept {
        assert(index < capacity_);
        return data_[index];
    }

    size_t Capacity() const noexcept {
        return capacity_;
    }

	const T * GetAddress() const noexcept {
		return data_;
	}

	T * GetAddress() noexcept {
		return data_;
	}

	void Swap(RawMemory<T> &other) noexcept {
		std::swap(capacity_, other.capacity_);
		std::swap(data_, other.data_);
	}

private:
	size_t capacity_ = 0;
	T *data_ = nullptr;
};
