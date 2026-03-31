#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace sjtu {

template<class T>
class deque {
private:
    static const size_t BLOCK_SIZE = 512;
    static const size_t MIN_MAP_SIZE = 8;

    struct Block {
        T* data;
        size_t capacity;

        Block() : data(nullptr), capacity(BLOCK_SIZE) {
            data = static_cast<T*>(::operator new(sizeof(T) * capacity));
        }

        ~Block() {
            if (data) {
                ::operator delete(data);
            }
        }

        Block(const Block&) = delete;
        Block& operator=(const Block&) = delete;
    };

    Block** map;
    size_t map_size;
    size_t first_block;
    size_t last_block;
    size_t first_index;
    size_t last_index;
    size_t element_count;

    void init_map() {
        map_size = MIN_MAP_SIZE;
        map = new Block*[map_size];
        for (size_t i = 0; i < map_size; ++i) {
            map[i] = nullptr;
        }
        first_block = map_size / 2;
        last_block = first_block;
        first_index = BLOCK_SIZE / 2;
        last_index = first_index;
        element_count = 0;
        map[first_block] = new Block();
    }

    void expand_map_front() {
        size_t new_map_size = map_size * 2;
        Block** new_map = new Block*[new_map_size];
        size_t offset = new_map_size / 2 - (last_block - first_block) / 2;

        for (size_t i = 0; i < new_map_size; ++i) {
            new_map[i] = nullptr;
        }

        for (size_t i = first_block; i <= last_block; ++i) {
            new_map[offset + (i - first_block)] = map[i];
        }

        last_block = offset + (last_block - first_block);
        first_block = offset;
        delete[] map;
        map = new_map;
        map_size = new_map_size;
    }

    void expand_map_back() {
        expand_map_front();
    }

public:
    class const_iterator;
    class iterator {
    private:
        deque* container;
        size_t block_idx;
        size_t elem_idx;

        friend class deque;
        friend class const_iterator;

    public:
        using difference_type = std::ptrdiff_t;
        using value_type = T;
        using pointer = T*;
        using reference = T&;
        using iterator_category = std::random_access_iterator_tag;

        iterator() : container(nullptr), block_idx(0), elem_idx(0) {}

        iterator(deque* c, size_t b, size_t e)
            : container(c), block_idx(b), elem_idx(e) {}

        iterator(const iterator& other)
            : container(other.container), block_idx(other.block_idx), elem_idx(other.elem_idx) {}

        iterator& operator=(const iterator& other) {
            container = other.container;
            block_idx = other.block_idx;
            elem_idx = other.elem_idx;
            return *this;
        }

        iterator operator+(const int& n) const {
            iterator result = *this;
            return result += n;
        }

        iterator operator-(const int& n) const {
            iterator result = *this;
            return result -= n;
        }

        int operator-(const iterator& rhs) const {
            if (container != rhs.container) {
                throw std::runtime_error("Iterators from different containers");
            }
            if (block_idx == rhs.block_idx) {
                return static_cast<int>(elem_idx) - static_cast<int>(rhs.elem_idx);
            }
            int result = 0;
            if (block_idx > rhs.block_idx) {
                result += BLOCK_SIZE - rhs.elem_idx;
                for (size_t i = rhs.block_idx + 1; i < block_idx; ++i) {
                    result += BLOCK_SIZE;
                }
                result += elem_idx;
            } else {
                result -= elem_idx;
                for (size_t i = block_idx + 1; i < rhs.block_idx; ++i) {
                    result -= BLOCK_SIZE;
                }
                result -= (BLOCK_SIZE - rhs.elem_idx);
            }
            return result;
        }

        iterator& operator+=(const int& n) {
            if (n >= 0) {
                int remaining = n;
                while (remaining > 0) {
                    int space_in_block = BLOCK_SIZE - elem_idx;
                    if (remaining < space_in_block) {
                        elem_idx += remaining;
                        remaining = 0;
                    } else {
                        remaining -= space_in_block;
                        ++block_idx;
                        elem_idx = 0;
                    }
                }
            } else {
                *this -= (-n);
            }
            return *this;
        }

        iterator& operator-=(const int& n) {
            if (n >= 0) {
                int remaining = n;
                while (remaining > 0) {
                    if (remaining <= static_cast<int>(elem_idx)) {
                        elem_idx -= remaining;
                        remaining = 0;
                    } else {
                        remaining -= (elem_idx + 1);
                        --block_idx;
                        elem_idx = BLOCK_SIZE - 1;
                    }
                }
            } else {
                *this += (-n);
            }
            return *this;
        }

        iterator& operator++() {
            ++elem_idx;
            if (elem_idx >= BLOCK_SIZE) {
                ++block_idx;
                elem_idx = 0;
            }
            return *this;
        }

        iterator operator++(int) {
            iterator temp = *this;
            ++(*this);
            return temp;
        }

        iterator& operator--() {
            if (elem_idx == 0) {
                --block_idx;
                elem_idx = BLOCK_SIZE - 1;
            } else {
                --elem_idx;
            }
            return *this;
        }

        iterator operator--(int) {
            iterator temp = *this;
            --(*this);
            return temp;
        }

        T& operator*() const {
            return container->map[block_idx]->data[elem_idx];
        }

        T* operator->() const {
            return &(container->map[block_idx]->data[elem_idx]);
        }

        bool operator==(const iterator& rhs) const {
            return container == rhs.container &&
                   block_idx == rhs.block_idx &&
                   elem_idx == rhs.elem_idx;
        }

        bool operator==(const const_iterator& rhs) const {
            return container == rhs.container &&
                   block_idx == rhs.block_idx &&
                   elem_idx == rhs.elem_idx;
        }

        bool operator!=(const iterator& rhs) const {
            return !(*this == rhs);
        }

        bool operator!=(const const_iterator& rhs) const {
            return !(*this == rhs);
        }
    };

    class const_iterator {
    private:
        const deque* container;
        size_t block_idx;
        size_t elem_idx;

        friend class deque;
        friend class iterator;

    public:
        using difference_type = std::ptrdiff_t;
        using value_type = T;
        using pointer = const T*;
        using reference = const T&;
        using iterator_category = std::random_access_iterator_tag;

        const_iterator() : container(nullptr), block_idx(0), elem_idx(0) {}

        const_iterator(const deque* c, size_t b, size_t e)
            : container(c), block_idx(b), elem_idx(e) {}

        const_iterator(const const_iterator& other)
            : container(other.container), block_idx(other.block_idx), elem_idx(other.elem_idx) {}

        const_iterator(const iterator& other)
            : container(other.container), block_idx(other.block_idx), elem_idx(other.elem_idx) {}

        const_iterator& operator=(const const_iterator& other) {
            container = other.container;
            block_idx = other.block_idx;
            elem_idx = other.elem_idx;
            return *this;
        }

        const_iterator operator+(const int& n) const {
            const_iterator result = *this;
            return result += n;
        }

        const_iterator operator-(const int& n) const {
            const_iterator result = *this;
            return result -= n;
        }

        int operator-(const const_iterator& rhs) const {
            if (container != rhs.container) {
                throw std::runtime_error("Iterators from different containers");
            }
            if (block_idx == rhs.block_idx) {
                return static_cast<int>(elem_idx) - static_cast<int>(rhs.elem_idx);
            }
            int result = 0;
            if (block_idx > rhs.block_idx) {
                result += BLOCK_SIZE - rhs.elem_idx;
                for (size_t i = rhs.block_idx + 1; i < block_idx; ++i) {
                    result += BLOCK_SIZE;
                }
                result += elem_idx;
            } else {
                result -= elem_idx;
                for (size_t i = block_idx + 1; i < rhs.block_idx; ++i) {
                    result -= BLOCK_SIZE;
                }
                result -= (BLOCK_SIZE - rhs.elem_idx);
            }
            return result;
        }

        const_iterator& operator+=(const int& n) {
            if (n >= 0) {
                int remaining = n;
                while (remaining > 0) {
                    int space_in_block = BLOCK_SIZE - elem_idx;
                    if (remaining < space_in_block) {
                        elem_idx += remaining;
                        remaining = 0;
                    } else {
                        remaining -= space_in_block;
                        ++block_idx;
                        elem_idx = 0;
                    }
                }
            } else {
                *this -= (-n);
            }
            return *this;
        }

        const_iterator& operator-=(const int& n) {
            if (n >= 0) {
                int remaining = n;
                while (remaining > 0) {
                    if (remaining <= static_cast<int>(elem_idx)) {
                        elem_idx -= remaining;
                        remaining = 0;
                    } else {
                        remaining -= (elem_idx + 1);
                        --block_idx;
                        elem_idx = BLOCK_SIZE - 1;
                    }
                }
            } else {
                *this += (-n);
            }
            return *this;
        }

        const_iterator& operator++() {
            ++elem_idx;
            if (elem_idx >= BLOCK_SIZE) {
                ++block_idx;
                elem_idx = 0;
            }
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator temp = *this;
            ++(*this);
            return temp;
        }

        const_iterator& operator--() {
            if (elem_idx == 0) {
                --block_idx;
                elem_idx = BLOCK_SIZE - 1;
            } else {
                --elem_idx;
            }
            return *this;
        }

        const_iterator operator--(int) {
            const_iterator temp = *this;
            --(*this);
            return temp;
        }

        const T& operator*() const {
            return container->map[block_idx]->data[elem_idx];
        }

        const T* operator->() const {
            return &(container->map[block_idx]->data[elem_idx]);
        }

        bool operator==(const iterator& rhs) const {
            return container == rhs.container &&
                   block_idx == rhs.block_idx &&
                   elem_idx == rhs.elem_idx;
        }

        bool operator==(const const_iterator& rhs) const {
            return container == rhs.container &&
                   block_idx == rhs.block_idx &&
                   elem_idx == rhs.elem_idx;
        }

        bool operator!=(const iterator& rhs) const {
            return !(*this == rhs);
        }

        bool operator!=(const const_iterator& rhs) const {
            return !(*this == rhs);
        }
    };

    deque() {
        init_map();
    }

    deque(const deque& other) {
        init_map();
        for (size_t i = 0; i < other.element_count; ++i) {
            push_back(other[i]);
        }
    }

    ~deque() {
        clear();
        if (map) {
            for (size_t i = 0; i < map_size; ++i) {
                if (map[i]) {
                    delete map[i];
                }
            }
            delete[] map;
        }
    }

    deque& operator=(const deque& other) {
        if (this != &other) {
            clear();
            for (size_t i = 0; i < other.element_count; ++i) {
                push_back(other[i]);
            }
        }
        return *this;
    }

    T& at(const size_t& pos) {
        if (pos >= element_count) {
            throw std::out_of_range("Index out of range");
        }
        return (*this)[pos];
    }

    const T& at(const size_t& pos) const {
        if (pos >= element_count) {
            throw std::out_of_range("Index out of range");
        }
        return (*this)[pos];
    }

    T& operator[](const size_t& pos) {
        size_t idx = first_index + pos;
        size_t block = first_block;
        while (idx >= BLOCK_SIZE) {
            idx -= BLOCK_SIZE;
            ++block;
        }
        return map[block]->data[idx];
    }

    const T& operator[](const size_t& pos) const {
        size_t idx = first_index + pos;
        size_t block = first_block;
        while (idx >= BLOCK_SIZE) {
            idx -= BLOCK_SIZE;
            ++block;
        }
        return map[block]->data[idx];
    }

    const T& front() const {
        if (element_count == 0) {
            throw std::runtime_error("Container is empty");
        }
        return map[first_block]->data[first_index];
    }

    const T& back() const {
        if (element_count == 0) {
            throw std::runtime_error("Container is empty");
        }
        if (last_index == 0) {
            return map[last_block - 1]->data[BLOCK_SIZE - 1];
        }
        return map[last_block]->data[last_index - 1];
    }

    iterator begin() {
        return iterator(this, first_block, first_index);
    }

    const_iterator cbegin() const {
        return const_iterator(this, first_block, first_index);
    }

    iterator end() {
        return iterator(this, last_block, last_index);
    }

    const_iterator cend() const {
        return const_iterator(this, last_block, last_index);
    }

    bool empty() const {
        return element_count == 0;
    }

    size_t size() const {
        return element_count;
    }

    void clear() {
        while (!empty()) {
            pop_back();
        }
    }

    iterator insert(iterator pos, const T& value) {
        if (pos == end()) {
            push_back(value);
            return iterator(this, last_block, last_index - 1);
        }

        if (pos == begin()) {
            push_front(value);
            return begin();
        }

        size_t idx = pos - begin();
        push_back(back());
        for (size_t i = element_count - 2; i > idx; --i) {
            (*this)[i] = (*this)[i - 1];
        }
        (*this)[idx] = value;

        return begin() + idx;
    }

    iterator erase(iterator pos) {
        if (pos == end()) {
            throw std::runtime_error("Cannot erase end iterator");
        }

        size_t idx = pos - begin();

        for (size_t i = idx; i < element_count - 1; ++i) {
            (*this)[i] = (*this)[i + 1];
        }
        pop_back();

        return begin() + idx;
    }

    void push_back(const T& value) {
        if (last_index == BLOCK_SIZE) {
            ++last_block;
            last_index = 0;
            if (last_block >= map_size) {
                expand_map_back();
            }
            if (!map[last_block]) {
                map[last_block] = new Block();
            }
        }

        new (&map[last_block]->data[last_index]) T(value);
        ++last_index;
        ++element_count;
    }

    void pop_back() {
        if (element_count == 0) {
            throw std::runtime_error("Container is empty");
        }

        --element_count;
        if (last_index == 0) {
            --last_block;
            last_index = BLOCK_SIZE - 1;
        } else {
            --last_index;
        }
        map[last_block]->data[last_index].~T();
    }

    void push_front(const T& value) {
        if (first_index == 0) {
            if (first_block == 0) {
                expand_map_front();
            }
            --first_block;
            first_index = BLOCK_SIZE;
            if (!map[first_block]) {
                map[first_block] = new Block();
            }
        }

        --first_index;
        new (&map[first_block]->data[first_index]) T(value);
        ++element_count;
    }

    void pop_front() {
        if (element_count == 0) {
            throw std::runtime_error("Container is empty");
        }

        map[first_block]->data[first_index].~T();
        ++first_index;
        --element_count;

        if (first_index >= BLOCK_SIZE) {
            ++first_block;
            first_index = 0;
        }
    }
};

}

#endif
