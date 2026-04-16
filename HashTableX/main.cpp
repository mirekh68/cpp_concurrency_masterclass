#include <iostream>
#include <thread>
#include <vector>
#include "hash_table_x.h"

void writer(parallel_hash_table& table, unsigned int start, unsigned int count)
{
	for (unsigned int i = start; i < start + count; i++)
	{
		table.SetItem(i, i * 10);
	}
}

int main()
{
	const unsigned int TABLE_SIZE = 1024;
	parallel_hash_table table(TABLE_SIZE);

	const int num_threads = 4;
	const unsigned int items_per_thread = 100;

	std::vector<std::thread> threads;
	for (int i = 0; i < num_threads; i++)
	{
		unsigned int start = i * items_per_thread + 1;
		threads.emplace_back(writer, std::ref(table), start, items_per_thread);
	}

	for (auto& t : threads)
	{
		t.join();
	}

	std::cout << "Items in table: " << table.GetItemCount() << std::endl;

	for (unsigned int i = 1; i <= 10; i++)
	{
		std::cout << "Key " << i << " -> Value " << table.GetItem(i) << std::endl;
	}
}
