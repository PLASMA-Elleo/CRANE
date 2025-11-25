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

    /// Get the analyze time, in second
    static double getClk()
    { return (double) clock() / CLOCKS_PER_SEC; }

    /// Start countdown
    template<typename T>
    static void timedTask(uint32_t timeLimit, T* task)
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
