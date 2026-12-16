#pragma once

#include <atomic>
#include <cstddef>

#include "../../utils/bench_engine.hpp"

namespace perf {

template <typename ListType>
double list_workload(int num_threads, int total_elements) {
   ListType list;
   int searches_per_thread = 144 / num_threads;
   double elapsed = 0.0;

   elapsed += bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int val = start; val < end; ++val) {
             if (val % 2 == 0)
                list.push_front(val);
             else
                list.push_back(val);
          }
       });

   bench::verify(list.size() == static_cast<size_t>(total_elements),
                 "list_workload: size mismatch after push");

   std::atomic<int> total_found{0};
   elapsed += bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int, int end) {
          int local_found = 0;
          for (int i = 0; i < searches_per_thread; ++i) {
             if (list.contains(end - 1 - i)) {
                ++local_found;
             }
          }
          total_found.fetch_add(local_found, std::memory_order_relaxed);
       });

   bench::verify(total_found.load() == searches_per_thread * num_threads,
                 "list_workload: contains count mismatch");

   const int half = total_elements / 2;
   std::atomic<size_t> total_popped{0};
   elapsed += bench::measure_parallel_chunks(
       num_threads, half, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             bool popped = (i % 2 == 0) ? list.pop_front() : list.pop_back();
             if (popped) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(half) &&
                     list.size() == static_cast<size_t>(total_elements - half),
                 "list_workload: pop count mismatch");

   elapsed += bench::measure_ms([&]() { list.clear(); });

   bench::verify(list.empty(), "list_workload: not empty after clear");
   return elapsed;
}

}  // namespace perf