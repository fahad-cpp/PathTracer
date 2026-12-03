#ifndef TIMER_H
#define TIMER_H
#include <chrono>
class Timer {
  public:
    float diff;
    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
    Timer() {
        startTime = std::chrono::high_resolution_clock::now();
    }
    void start() {
        startTime = std::chrono::high_resolution_clock::now();
    }
    void stop() {
        std::chrono::time_point<std::chrono::high_resolution_clock> endTime = std::chrono::high_resolution_clock::now();

        diff = std::chrono::duration<float, std::chrono::milliseconds::period>(endTime - startTime).count();
    }
    std::string getTimeString() {
        uint32_t milliseconds = diff;
        uint32_t seconds = diff / 1000;
        uint32_t minutes = seconds / 60;
        uint32_t hours = minutes / 60;
        uint32_t days = hours / 24;

        std::string result;
        if (days >= 1) {
            hours -= (24 * days);
            minutes -= ((24 * 60) * days);
            seconds -= ((24 * 60 * 60) * days);
            milliseconds -= ((24 * 60 * 60 * 1000) * days);
            result += std::to_string(days) + " days ";
        }
        if (hours >= 1) {
            minutes -= (60 * hours);
            seconds -= ((60 * 60) * hours);
            milliseconds -= ((60 * 60 * 1000) * hours);
            result += std::to_string(hours) + " hours ";
        }
        if (minutes >= 1) {
            seconds -= (60 * minutes);
            milliseconds -= ((60 * 1000) * minutes);
            result += std::to_string(minutes) + " minutes ";
        }
        if (seconds >= 1) {
            milliseconds -= (1000 * seconds);
            result += std::to_string(seconds) + " seconds ";
        }
        if (milliseconds >= 1.f) {
            result += std::to_string(milliseconds) + " ms ";
        }
        return result;
    }
};
#endif