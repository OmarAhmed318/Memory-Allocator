#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <limits>

// ============================================================
//  DOMAIN LAYER — Pure data structures
// ============================================================


struct Hole {
    int start;
    int size;
};


struct Segment {
    std::string name;
    int         size;
    int         start;
};


struct Process {
    std::string          pid;
    std::vector<Segment> segments;
};

// One row in the global allocated-partitions table
struct AllocEntry {
    std::string pid;
    std::string segName;
    int         start;
    int         size;
};

// ============================================================
//  SERVICE LAYER — All allocation / deallocation logic
// ============================================================
class MemoryManager {
public:
    int totalMemory;
    std::vector<Hole>       holes;
    std::vector<AllocEntry> allocated;


    struct AllocResult {
        bool        success;
        std::string errorMessage;
    };


    explicit MemoryManager(int total, const std::vector<Hole>& initialHoles)
        : totalMemory(total), holes(initialHoles)
    {
        sortHoles();
    }


    MemoryManager() : totalMemory(0) {}


    AllocResult allocate(Process& proc, const std::string& method) {
        // Work on a copy of holes so we can roll back on partial failure
        std::vector<Hole>       holesCopy = holes;
        std::vector<AllocEntry> newEntries;

        for (auto& seg : proc.segments) {
            auto chosen = (method == "first")
            ? linearFirstFit(holesCopy, seg.size)
            : linearBestFit (holesCopy, seg.size);

            if (chosen == holesCopy.end()) {
                return { false,
                        "Segment \"" + seg.name + "\" (size " +
                            std::to_string(seg.size) + ") of process " +
                            proc.pid + " cannot fit in any available hole.\n" +
                            "Process " + proc.pid + " was NOT allocated." };
            }

            seg.start = chosen->start;
            newEntries.push_back({ proc.pid, seg.name, chosen->start, seg.size });

            int remaining = chosen->size - seg.size;
            if (remaining > 0) {
                chosen->start += seg.size;
                chosen->size   = remaining;
            } else {
                holesCopy.erase(chosen);
            }
        }

        holes = holesCopy;
        sortHoles();
        for (auto& e : newEntries)
            allocated.push_back(e);

        return { true, "" };
    }

    bool deallocate(const std::string& pid) {
        std::vector<AllocEntry> toFree, remaining;
        for (auto& e : allocated) {
            if (e.pid == pid) toFree.push_back(e);
            else              remaining.push_back(e);
        }
        if (toFree.empty()) return false;

        for (auto& e : toFree)
            holes.push_back({ e.start, e.size });

        allocated = remaining;
        sortHoles();
        mergeHoles();
        return true;
    }


    bool isAllocated(const std::string& pid) const {
        for (auto& e : allocated)
            if (e.pid == pid) return true;
        return false;
    }


    std::vector<std::string> activeProcesses() const {
        std::vector<std::string> pids;
        for (auto& e : allocated)
            if (std::find(pids.begin(), pids.end(), e.pid) == pids.end())
                pids.push_back(e.pid);
        return pids;
    }

private:
    void sortHoles() {
        std::sort(holes.begin(), holes.end(),
                  [](const Hole& a, const Hole& b){ return a.start < b.start; });
    }

    void mergeHoles() {
        if (holes.size() < 2) return;
        std::vector<Hole> merged;
        merged.push_back(holes[0]);
        for (std::size_t i = 1; i < holes.size(); ++i) {
            Hole& last = merged.back();
            if (last.start + last.size >= holes[i].start) {
                int newEnd = std::max(last.start + last.size,
                                      holes[i].start + holes[i].size);
                last.size = newEnd - last.start;
            } else {
                merged.push_back(holes[i]);
            }
        }
        holes = merged;
    }

    static std::vector<Hole>::iterator
    linearFirstFit(std::vector<Hole>& h, int size) {
        for (auto it = h.begin(); it != h.end(); ++it)
            if (it->size >= size) return it;
        return h.end();
    }

    static std::vector<Hole>::iterator
    linearBestFit(std::vector<Hole>& h, int size) {
        auto best     = h.end();
        int  bestSize = std::numeric_limits<int>::max();
        for (auto it = h.begin(); it != h.end(); ++it) {
            if (it->size >= size && it->size < bestSize) {
                bestSize = it->size;
                best = it;
            }
        }
        return best;
    }
};