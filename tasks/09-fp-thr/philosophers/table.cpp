#include "table.hpp"

void Table::StartEating(size_t i) {
    size_t left = LeftFork(i);
    size_t right = RightFork(i);

    if (i == forks_.size() - 1) {
        forks_[right].lock();
        forks_[left].lock();
    } else {
        forks_[left].lock();
        forks_[right].lock();
    }
}

void Table::StopEating(size_t i) {
    size_t left = LeftFork(i);
    size_t right = RightFork(i);

    forks_[left].unlock();
    forks_[right].unlock();
}

size_t Table::RightFork(size_t i) const {
    ++i;
    if (i == forks_.size()) {
        i = 0;
    }
    return i;
}

size_t Table::LeftFork(size_t i) const {
    return i;
}