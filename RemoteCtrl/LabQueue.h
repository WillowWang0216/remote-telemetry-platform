#pragma once
#include <queue>
#include <mutex>
#include <vector>
#include <functional>

template<typename T, typename C, typename F>
class CLabQueue
{
public:
    CLabQueue(C* obj, F func) : m_obj(obj), m_func(func) {}
    bool PushBack(T& item) {
        std::lock_guard<std::mutex> lock(m_lock);
        if (m_queue.size() > 100) return false;
        m_queue.push(item);
        return true;
    }
    bool PopFront(T& item) {
        std::lock_guard<std::mutex> lock(m_lock);
        if (m_queue.empty()) return false;
        item = m_queue.front();
        m_queue.pop();
        return true;
    }
    size_t Size() {
        std::lock_guard<std::mutex> lock(m_lock);
        return m_queue.size();
    }
    bool Empty() {
        std::lock_guard<std::mutex> lock(m_lock);
        return m_queue.empty();
    }
    C* m_obj;
    F m_func;
    std::queue<T> m_queue;
    std::mutex m_lock;
};
