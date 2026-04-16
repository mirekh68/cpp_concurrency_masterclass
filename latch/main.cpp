#include <iostream>
#include <thread>
#include <vector>
#include "Latch.h"

void foo(Latch& latch, int id)
{
	std::cout << "Thread " << id << " waiting at latch\n";
	latch.wait();
	std::cout << "Thread " << id << " passed the latch\n";
}

int main()
{
	const int num_threads = 5;
	Latch latch(num_threads);

	std::vector<std::thread> threads;
	for (int i = 0; i < num_threads; i++)
	{
		threads.emplace_back(foo, std::ref(latch), i);
	}

	for (auto& t : threads)
	{
		t.join();
	}

	std::cout << "All threads passed the latch\n";
}
