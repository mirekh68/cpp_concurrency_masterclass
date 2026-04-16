#include <thread>
#include <barrier>
#include <atomic>
#include <iostream>

void func(std::barrier<>& cur_barier, std::atomic<int>& counter)
{
    ++counter;
    //std::cout  << counter << "\n";
    cur_barier.arrive_and_wait();
    std::cout << "Current value after barrier :" << counter << "\n";
}

int main()
{
    std::barrier bar(3);
    std::atomic<int> current(0);
    std::thread thr1(func, std::ref(bar), std::ref(current));
    std::thread thr2(func, std::ref(bar), std::ref(current));
    std::thread thr3(func, std::ref(bar), std::ref(current));
    std::thread thr4(func, std::ref(bar), std::ref(current));
    std::thread thr5(func, std::ref(bar), std::ref(current));
    std::thread thr6(func, std::ref(bar), std::ref(current));
    thr1.join();
    thr2.join();
    thr3.join();
    thr4.join();
    thr5.join();
    thr6.join();
}
