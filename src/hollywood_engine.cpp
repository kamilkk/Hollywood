#include "hollywood_engine.h"

HollywoodEngine::HollywoodEngine() = default;

void HollywoodEngine::schedule_event(int delay_ms, std::function<void()> action) {
    event_queue_.push({delay_ms, current_sequence_id_++, std::move(action)});
}

void HollywoodEngine::tick(int current_time_ms) {
    while (!event_queue_.empty() && event_queue_.top().execution_time <= current_time_ms) {
        event_queue_.top().action();
        event_queue_.pop();
    }
}