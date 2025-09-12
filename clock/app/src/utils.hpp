#ifndef UTILS_HPP
#define UTILS_HPP

#define __PACKED __attribute__((__packed__))

template <typename T>
class Null {
   private:
    T value;
    bool hasValue;

   public:
    Null() {
        hasValue = false;
    }

    Null(T val) {
        value = val;
        hasValue = true;
    }

    bool isEmpty() {
        return !hasValue;
    }

    void set(T val) {
        value = val;
        hasValue = true;
    }

    T get() {
        return value;
    }

    explicit operator bool() const { return hasValue; }

    T &operator*() {
        return value;
    }
    const T &operator*() const {
        return value;
    }

    T *operator->() {
        return &value;
    }
    const T *operator->() const {
        return &value;
    }

    operator T() const { return value; }

    bool operator==(const Null<T> &other) const {
        if (hasValue != other.hasValue) return false;
        return !hasValue || (value == other.value);
    }
    bool operator!=(const Null<T> &other) const { return !(*this == other); }
};

void print_current_thread_info();

#endif  // UTILS_HPP
