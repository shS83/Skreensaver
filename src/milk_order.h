#pragma once
#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

namespace Milk {
class Order {
    std::vector<int> items;
    std::size_t cursor=0;
    std::mt19937 random{std::random_device{}()};
public:
    int start(int count,int selected) {
        items.resize(count);
        std::iota(items.begin(),items.end(),0);
        std::shuffle(items.begin(),items.end(),random);
        cursor=0;
        if (items.empty()) return -1;
        if (selected>=0 && selected<count)
            std::iter_swap(items.begin(),std::find(items.begin(),items.end(),selected));
        return items.front();
    }
    int next() {
        if (items.empty()) return -1;
        if (++cursor==items.size()) {
            const int last=items.back();
            std::shuffle(items.begin(),items.end(),random);
            if (items.size()>1 && items.front()==last) std::swap(items[0],items[1]);
            cursor=0;
        }
        return items[cursor];
    }
};
}
