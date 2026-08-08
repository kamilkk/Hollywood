#pragma once
#include <queue>
#include <vector>
#include <functional>

struct SimulationEvent {
    int execution_time;
    int sequence_id;                // tie-breaker for stable sorting
    std::function<void()> action;

    bool operator<(const SimulationEvent& other) const {
        if (execution_time == other.execution_time) {
            return sequence_id > other.sequence_id; 
        }
        return execution_time > other.execution_time;
    }
};

class HollywoodEngine {
public:
    HollywoodEngine();
    void schedule_event(int delay_ms, std::function<void()> action);
    void tick(int current_time_ms);
private:
    std::priority_queue<SimulationEvent> event_queue_;
    int current_sequence_id_ = 0;
};