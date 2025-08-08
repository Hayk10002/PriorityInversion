#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <format>

#define BS_THREAD_POOL_NATIVE_EXTENSIONS
#include "BS_thread_pool.hpp"

std::mutex mtx;
std::atomic_bool high_waits_for_mtx = false;
bool logging = false;

void low_priority_task(std::stop_token stoken, bool priority_inheritence, std::chrono::microseconds& time_worked) 
{
    time_worked = std::chrono::microseconds(0);
    BS::this_thread::set_os_thread_priority(BS::os_thread_priority::lowest);
    std::vector<bool> affinity(std::thread::hardware_concurrency(), false);
    affinity[0] = true;
    BS::this_thread::set_os_thread_affinity(affinity);
    while(!stoken.stop_requested())
    {
        if(logging) std::cout << "[LOW] Locking the mutex\n";
        std::unique_lock<std::mutex> lock(mtx);
        if(logging) std::cout << "[LOW] Mutex locked, performing low priority task\n";
        auto start = std::chrono::steady_clock::now();
        for (volatile int i = 0; i < 10000000;)
        {
            if (priority_inheritence && i % 1000 == 0 && high_waits_for_mtx && BS::this_thread::get_os_thread_priority() != BS::os_thread_priority::highest)
            {
                if(logging) std::cout << "[LOW] High priority task is waiting for mutex, boosting priority\n";
                BS::this_thread::set_os_thread_priority(BS::os_thread_priority::highest);
            }
            int j = i + 1;
            i = j;
        } 
        auto time = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start);
        if(logging) std::cout << std::format("[LOW] Low priority task completed in {:>6}, releasing mutex\n", time);
        time_worked += time;
        lock.unlock();
        if (BS::this_thread::get_os_thread_priority() != BS::os_thread_priority::lowest)
        {
            if(logging) std::cout << "[LOW] Resetting priority to lowest\n";
            BS::this_thread::set_os_thread_priority(BS::os_thread_priority::lowest);
        }
    }
}

void middle_priority_task(std::stop_token stoken) 
{
    BS::this_thread::set_os_thread_priority(BS::os_thread_priority::normal);
    std::vector<bool> affinity(std::thread::hardware_concurrency(), false);
    affinity[0] = true;
    BS::this_thread::set_os_thread_affinity(affinity);
    if(logging) std::cout << "[MID] Starting mid priority work\n";
    for (volatile int i = 0; !stoken.stop_requested();)
    {
        int j = i + 1;
        i = j;
    }
    if(logging) std::cout << "[MID] Middle priority task completed\n";
}

void high_priority_task(std::stop_token stoken, std::chrono::microseconds& time_worked) 
{
    time_worked = std::chrono::microseconds(0);
    BS::this_thread::set_os_thread_priority(BS::os_thread_priority::highest);
    std::vector<bool> affinity(std::thread::hardware_concurrency(), false);
    affinity[0] = true;
    BS::this_thread::set_os_thread_affinity(affinity);
    while(!stoken.stop_requested())
    {
        if(logging) std::cout << "[High] Locking the mutex\n";
        high_waits_for_mtx = true;
        std::lock_guard<std::mutex> lock(mtx);
        high_waits_for_mtx = false;
        if(logging) std::cout << "[High] Mutex locked, performing high priority task\n";
        auto start = std::chrono::steady_clock::now();
        for (volatile int i = 0; i < 10000000;)
        {
            int j = i + 1;
            i = j;
        } 
        auto time = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start);
        if(logging) std::cout << std::format("[High] High priority task completed in {:>6}, releasing mutex\n", time);
        time_worked += time;
    }
}


void run(bool priority_inheritence) 
{
    std::chrono::microseconds low_time_worked, high_time_worked;
    std::jthread low_thread(low_priority_task, priority_inheritence, std::ref(low_time_worked));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Ensure mid priority thread starts after low
    
    std::jthread mid_thread(middle_priority_task);

    std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Ensure high priority thread starts after mid
    
    std::jthread high_thread(high_priority_task, std::ref(high_time_worked));

    std::this_thread::sleep_for(std::chrono::seconds(10)); // Let the threads run for a while

    low_thread.request_stop();
    mid_thread.request_stop();
    high_thread.request_stop();

    low_thread.join();
    mid_thread.join();
    high_thread.join();

    std::cout << std::format("Low  priority task time: {:>10}\n", low_time_worked);
    std::cout << std::format("High priority task time: {:>10}\n", high_time_worked);
}

int main(int argc, char* argv[]) 
{
    if (argc > 1) logging = (std::string(argv[1]) == "--log");

    std::cout << "\nRunning with priority inheritance disabled:\n";
    run(false); // Run without priority inheritance
    
    std::cout << "Running with priority inheritance enabled:\n";
    run(true); // Run with priority inheritance

    return 0;
}