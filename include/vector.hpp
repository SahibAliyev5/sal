#pragma once

#include <cstddef>
#include <new>
#include <utility>
#include <cassert>
#include <stdexcept>
#include <cstdint>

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
                ++size_;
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
                ++size_;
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

    // Reserve at least new_capacity number of elements
    void reserve(std::size_t new_capacity){
        if(new_capacity <= capacity_){
            return;
        }
        T* new_data = static_cast<T*>(::operator new(new_capacity * sizeof(T)));
        std::size_t i = 0;
        try{
            for(i = 0; i < size_; ++i){
                new (new_data + i) T(std::move_if_noexcept(data_[i]));
            }
        }
        catch(...){
            while(i){
                --i;
                new_data[i].~T();
            }
            ::operator delete(new_data);
            throw;
        }
        
        while(i){
            --i;
            data_[i].~T();
        }
        ::operator delete(data_);

        data_ = new_data;
        capacity_ = new_capacity;
    }

    void push_back(T const& element){
        push_back_imp(element);
    }

    void push_back(T&& element) {
        push_back_imp(std::move(element));
    }

    void pop_back(){
        assert(!empty());
        --size_;
        data_[size_].~T();
    }

    void clear() noexcept {
        while(size_){
            --size_;
            data_[size_].~T();
        }
    }

    T const& at(std::size_t index) const {
        if(index >= size_){
            throw std::out_of_range("sal::vector::at: index out of range");
        }
        return data_[index];
    }

    T& at(std::size_t index) {
        if(index >= size_){
            throw std::out_of_range("sal::vector::at: index out of range");
        }
        return data_[index];
    }
    T const& front() const {
        assert(!empty());
        return data_[0];
    }
    T& front() {
        assert(!empty());
        return data_[0];
    }

    T const& back() const {
        assert(!empty());
        return data_[size_ - 1];
    }
    T& back() {
        assert(!empty());
        return data_[size_ - 1];
    }
    
    T const* data() const noexcept{
        return data_;
    }
    T* data() noexcept {
        return data_;
    }

    T const* begin() const noexcept {
        return data_;
    }
    T* begin() noexcept {
        return data_;
    }

    T const* end() const noexcept {
        return data_ + size_;
    }
    T* end() noexcept {
        return data_ + size_;
    }

    T const* cbegin() const noexcept {
        return data_;
    }
    T const* cend() const noexcept {
        return data_ + size_;
    }

    void resize(std::size_t new_size){
        resize_imp(new_size);
    }
    void resize(std::size_t new_size, T const& element){
        resize_imp(new_size, element);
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

    template<typename U>
    void push_back_imp(U&& element){
        if(size_ == capacity_){
            // reserve(capacity_ == 0 ? 1: capacity_ * 2);
            std::size_t new_capacity = (capacity_ == 0 ? 1: capacity_ * 2);
            T* new_data = static_cast<T*>(::operator new(new_capacity * sizeof(T)));
            std::size_t i = 0;
            bool push_success = false;
            try{
                new (new_data + size_) T(std::forward<U>(element));
                push_success = true;
                for(i = 0; i < size_; ++i){
                    new (new_data + i) T(std::move_if_noexcept(data_[i]));
                }
            }
            catch(...){
                if(push_success){
                    new_data[size_].~T();
                }
                while(i){
                    --i;
                    new_data[i].~T();
                }
                ::operator delete(new_data);
                throw;
            }
            for(std::size_t i = 0; i < size_; ++i){
                data_[i].~T();
            }
            ::operator delete(data_);
            data_ = new_data;
            capacity_ = new_capacity;
        }
        else{
            new (data_ + size_) T(std::forward<U>(element));
        }
        ++size_;
    }

    template<typename... Args>
    void resize_imp(std::size_t new_size, Args const&... args){
        if(new_size < size_){
            while(size_ > new_size) {
                --size_;
                data_[size_].~T();
            }
            return;
        }

        // Calculate the needed capacity
        std::size_t new_capacity = capacity_;
        if(new_size > 0 && new_capacity == 0){
            new_capacity = 1;
        }
        while (new_capacity < new_size && new_capacity <= (SIZE_MAX >> 1)) {
            new_capacity = new_capacity * 2;
        }
        if(new_capacity < new_size) {
            new_capacity = new_size;
        }

        bool cap_increase_needed = (new_capacity > capacity_);
        if(!cap_increase_needed){
            std::size_t prev_size = size_;
            try {
                while(size_ < new_size){
                    new (data_ + size_) T(args...);
                    ++size_;
                }
            }
            catch(...){
                while(size_ > prev_size){
                    --size_;
                    data_[size_].~T();
                }
                throw;
            }
            return;
        }
        
        std::size_t index =  new_size;
        T* new_data = static_cast<T*>(::operator new(new_capacity * sizeof(T)));
        try {
            while(index > size_){
                --index;
                new (new_data + index) T(args...);
            }
            while(index){
                --index;
                new (new_data + index) T(std::move_if_noexcept(data_[index]));
            }
        }
        catch(...){
            while(index + 1 < new_size){
                ++index;
                new_data[index].~T();
            }
            ::operator delete(new_data);
            throw;
        }
        
        while(size_){
            --size_;
            data_[size_].~T();
        }
        ::operator delete(data_);
        data_ = new_data;
        size_ = new_size;
        capacity_ = new_capacity;
    }
};

}