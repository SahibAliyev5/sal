#pragma once

#include <cstddef>
#include <new>


namespace sal{

template<typename T>
class vector{
public:
    vector() noexcept = default;
    ~vector() noexcept{
        destroy_deallocate();
    }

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