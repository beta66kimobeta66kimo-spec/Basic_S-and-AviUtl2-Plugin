#include "Application/DataTaskExecutor.h"
#include <future>
#include <iostream>
#include <stdexcept>

void Require(bool condition){if(!condition)throw std::runtime_error("executor contract failed");}
int main()
{
    using Executor=Application::DataTaskExecutor;
    {
        Executor pool({1,2,128});
        std::promise<void> started,release;
        const auto gate=release.get_future().share();
        std::vector<int> order;
        Require(pool.Submit([&](std::stop_token){started.set_value();gate.wait();},96));
        Require(started.get_future().wait_for(std::chrono::seconds(2))==std::future_status::ready);
        Require(pool.Submit([&](std::stop_token){order.push_back(1);},16));
        Require(pool.Submit([&](std::stop_token){order.push_back(2);},16,Executor::Priority::Interactive));
        Require(pool.ReservedBytes()==128);
        Require(!pool.Submit([](std::stop_token){},1));
        release.set_value();pool.Shutdown();
        Require(order==std::vector<int>({2,1}));
        Require(pool.ReservedBytes()==0);
        Require(!pool.Submit([](std::stop_token){},0));
    }
    {
        Executor pool({2,4,1024});
        std::promise<void> started;
        std::atomic<bool> cancelled=false;
        Require(pool.Submit([&](std::stop_token stop)
        {started.set_value();while(!stop.stop_requested())std::this_thread::yield();cancelled=true;},100));
        Require(started.get_future().wait_for(std::chrono::seconds(2))==std::future_status::ready);
        Require(pool.Submit([](std::stop_token){throw std::runtime_error("expected");},100));
        pool.Shutdown();
        Require(cancelled && pool.FailedTasks()==1 && pool.ReservedBytes()==0);
    }
    std::cout<<"DataTaskExecutorTests passed\n";
}
