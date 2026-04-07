#ifndef LINEARSCAN_HPP
#define LINEARSCAN_HPP

#include <string>
#include <vector>
#include <set>

class Location {
public:
    virtual std::string show() const = 0;
    virtual int getId() const = 0;
};

class Register : public Location {
private:
    int regId;
public:
    Register(int regId) : regId(regId) {}
    virtual std::string show() const {
        return "reg" + std::to_string(regId);
    }
    virtual int getId() const {
        return regId;
    }
};

class StackSlot : public Location {
public:
    StackSlot() {}
    virtual std::string show() const {
        return "stack";
    }
    virtual int getId() const {
        return -1;
    }
};

struct LiveInterval {
    int startpoint;
    int endpoint;
    Location* location = nullptr;
};

struct CompareEndpoint {
    bool operator()(const LiveInterval* a, const LiveInterval* b) const {
        return a->endpoint < b->endpoint;
    }
};

class LinearScanRegisterAllocator {
private:
    int regNum;
    std::vector<int> freeRegisters;
    std::set<LiveInterval*, CompareEndpoint> active;

    void expireOldIntervals(LiveInterval& i) {
        auto it = active.begin();
        while (it != active.end()) {
            if ((*it)->endpoint < i.startpoint) {
                freeRegisters.push_back((*it)->location->getId());
                it = active.erase(it);
            } else {
                break;
            }
        }
    }

    void spillAtInterval(LiveInterval& i) {
        LiveInterval* spill = &i;
        if (!active.empty()) {
            auto last = std::prev(active.end());
            if ((*last)->endpoint > i.endpoint) {
                spill = *last;
            }
        }

        if (spill != &i) {
            i.location = spill->location;
            spill->location = new StackSlot();
            active.erase(spill);
            active.insert(&i);
        } else {
            i.location = new StackSlot();
        }
    }

public:
    LinearScanRegisterAllocator(int regNum) : regNum(regNum) {
        for (int i = regNum - 1; i >= 0; --i) {
            freeRegisters.push_back(i);
        }
    }

    void linearScanRegisterAllocate(std::vector<LiveInterval>& intervalList) {
        for (auto& i : intervalList) {
            expireOldIntervals(i);
            if (!freeRegisters.empty()) {
                int regId = freeRegisters.back();
                freeRegisters.pop_back();
                i.location = new Register(regId);
                active.insert(&i);
            } else {
                spillAtInterval(i);
            }
        }
    }
};

#endif
