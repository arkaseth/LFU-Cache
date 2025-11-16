#include <iostream>
#include <algorithm>
#include <list>
#include <vector>
#include <unordered_map>
#include <memory>

class LFUCache
{
private:
    size_t capacity;
    size_t size;
    int minFreq;

    // freq -> list of keys, most recent at front
    std::unordered_map<int, std::list<int>> freqList;
    // key -> (val, freq)
    std::unordered_map<int, std::pair<int, int>> keyValFreq;
    // key -> iterator for freqList[freq], O(1) erase
    std::unordered_map<int, std::list<int>::iterator> keyIter;

    void increaseFreq(int key)
    {
        // get val and freq by reference
        auto &vf = keyValFreq[key];
        int val = vf.first;
        int freq = vf.second;

        // remove key from current freq list, using reference to avoid copy
        auto &lst = freqList[freq];
        lst.erase(keyIter[key]);
        if (lst.empty())
        {
            freqList.erase(freq);
            // if freq == minFreq and list now empty, increment minFreq
            if (freq == minFreq)
                minFreq++;
        }

        // move key, val to freq+1
        int newFreq = freq + 1;
        freqList[newFreq].push_front(key);
        keyIter[key] = freqList[newFreq].begin();
        keyValFreq[key].second = newFreq;
    }

    void evictIfNeeded()
    {
        if (size < capacity)
            return;

        // evict one key from minFreq list via LRU, using reference to avoid copy
        auto &lst = freqList[minFreq];
        int keyToRemove = lst.back();
        lst.pop_back();
        if (lst.empty())
            freqList.erase(minFreq);

        // erase from other maps
        keyValFreq.erase(keyToRemove);
        keyIter.erase(keyToRemove);
        size--;
    }

public:
    LFUCache(int cap) : capacity(static_cast<size_t>(cap)), size(0), minFreq(0) {}
    ~LFUCache() = default;

    void put(int key, int val)
    {
        if (!capacity)
            return;

        auto it = keyValFreq.find(key);

        if (it != keyValFreq.end())
        {
            keyValFreq[key].first = val;
            increaseFreq(key);
            return;
        }

        if (size == capacity)
            evictIfNeeded();

        // insert new key
        keyValFreq[key] = std::make_pair(val, 1);
        freqList[1].push_front(key);
        keyIter[key] = freqList[1].begin();
        minFreq = 1;
        size++;
    }

    int get(int key)
    {
        auto it = keyValFreq.find(key);

        if (it == keyValFreq.end())
            return -1;
        int val = it->second.first;
        increaseFreq(key);

        return val;
    }
};

int main()
{
    LFUCache cache(2);

    cache.put(1, 10);
    cache.put(2, 20);
    std::cout << cache.get(1) << "\n"; // prints 10
    cache.put(3, 30);                  // evicts key 2
    std::cout << cache.get(2) << "\n"; // prints -1
    std::cout << cache.get(3) << "\n"; // prints 30
    cache.put(4, 40);                  // evicts key 3 since freq lowest
    std::cout << cache.get(1) << "\n"; // prints 10
    std::cout << cache.get(3) << "\n"; // prints -1
    std::cout << cache.get(4) << "\n"; // prints 40

    return 0;
}