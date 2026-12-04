#pragma once

#include <cstddef>
#include <new>
#include <utility>


namespace sal{

template<typename T>
class vector{
public:
    vector() noexcept = default;
    ~vector() noexcept{
        destroy_deallocate();
    }

    // Size constructor
    explicit vector(std::size_t const st_size) {
        if(st_size == 0){
            return;
        }
        capacity_ = st_size;
        data_ = static_cast<T*>(::operator new(capacity_ * sizeof(T)));
        try{
            while(size_ < capacity_){
                new (data_ + size_) T();
                size_++;
            }
        }
        catch(...){
            destroy_deallocate();
            throw;
        }
    }

    // Copy constructor
    vector(vector const& other){
        if(other.size_ == 0){
            return;
        }
        capacity_ = other.size_;
        data_ = static_cast<T*>(::operator new(capacity_ * sizeof(T)));
        size_ = 0;
        try{
            while(size_ < other.size_){
                new (data_ + size_) T(other[size_]);
                size_++;
            }
        }
        catch(...){
            destroy_deallocate();
            throw;
        }
    }

    // Move constructor
    vector(vector&& other) noexcept
    : data_(other.data_)
    , size_(other.size_)
    , capacity_(other.capacity_){
        other.size_ = 0;
        other.capacity_ = 0;
        other.data_ = nullptr;
    }

    // Copy assignment
    vector& operator=(vector const& other) {
        vector tmp(other);
        swap(tmp);
        return *this;
    }

    // Move assignment
    vector& operator=(vector&& other) noexcept {
        vector tmp(std::move(other));
        swap(tmp);
        return *this;
    }

    void swap(vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }


    T const& operator[](std::size_t const index) const {
        return data_[index];
    }
    T& operator[](std::size_t const index){
        return data_[index];
    }

    std::size_t size() const noexcept{
        return size_;
    }
    std::size_t capacity() const noexcept{
        return capacity_;
    }
    bool empty() const noexcept{
        return size_ == 0;
    }

private:
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void destroy_deallocate() noexcept {
        while(size_){
            --size_;
            data_[size_].~T();
        }
        ::operator delete(data_);
        size_ = 0;
        capacity_ = 0;
        data_ = nullptr;
    }
};

}