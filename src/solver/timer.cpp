#include "timer.h"

Timer::Timer() : running(false) {}

void Timer::start() {
    startTime = std::chrono::high_resolution_clock::now();
    running = true;
}

void Timer::stop() {
    if (running) {
        stopTime = std::chrono::high_resolution_clock::now();
        running = false;
    }
}

double Timer::getTime() const {
    std::chrono::duration<double> elapsed = running
        ? std::chrono::high_resolution_clock::now() - startTime
        : stopTime - startTime;
    return elapsed.count();
}
