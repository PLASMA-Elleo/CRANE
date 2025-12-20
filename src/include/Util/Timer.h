/**
 * Timer.h
 * @author kisslune
 * @desc Timer.
 */

#ifndef CREST_TIMER_H
#define CREST_TIMER_H

#include <ctime>
#include <atomic>
#include <thread>
#include <chrono>
#include "Util/Util.h"

namespace CREST
{
class Timer
{
public:
    Timer() : _completedTask(false)
    {};

    static std::chrono::time_point<std::chrono::high_resolution_clock> initTime;

    /// Get the analyze time, in second
    static double getClk()
    {
        auto now = std::chrono::high_resolution_clock::now();
        return (double) std::chrono::duration_cast<std::chrono::milliseconds>(now - initTime).count() / TIME_INTERVAL;
    }

    /// Start countdown
    template<typename T>
    static void timedTask(uint32_t timeLimit, T *task)
    {
        Timer timer;
        std::thread counter([&timer, timeLimit]() { timer.countdown(timeLimit); });

        (*task)();
        timer.taskCompleted();
        counter.join();
    }

private:
    /// Countdown function
    void countdown(uint32_t t)
    {
        double start = getClk();
        while (getClk() - start < t)
        {
            if (_completedTask)
                return;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        wrnmsg() << "Exceed time limit (" << t << " seconds)! Program terminates..." << std::endl;
        exit(1);
    }

    void taskCompleted()
    {
        _completedTask = true;
    }

    std::atomic<bool> _completedTask;
};
}

#endif //CREST_TIMER_H
