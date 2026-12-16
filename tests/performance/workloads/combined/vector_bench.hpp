#pragma once

#include <atomic>
#include <cstddef>

#include "../../utils/bench_engine.hpp"

namespace perf {

template <typename VectorType>
double vector_workload(int num_threads, int total_elements) {
   VectorType vec;
   double elapsed = 0.0;

   elapsed += bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int i = start; i < end; ++i) {
             vec.push_back(i);
          }
       });

   bench::verify(vec.size() == static_cast<size_t>(total_elements),
                 "vector_workload: size mismatch after push_back");

   elapsed += bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int i = start; i < end; ++i) {
             size_t idx = static_cast<size_t>(i);
             int val = vec.get(idx) + 1;
             vec.set(idx, val);
          }
       });

   long long actual_sum = 0;
   for (int i = 0; i < total_elements; ++i) {
      actual_sum += vec.get(static_cast<size_t>(i));
   }
   const long long expected_sum =
       static_cast<long long>(total_elements) * (total_elements + 1) / 2;
   bench::verify(actual_sum == expected_sum,
                 "vector_workload: checksum mismatch after get/set");

   const int half = total_elements / 2;
   std::atomic<size_t> total_popped{0};
   elapsed += bench::measure_parallel_chunks(
       num_threads, half, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             if (vec.pop_back()) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(half) &&
                     vec.size() == static_cast<size_t>(total_elements - half),
                 "vector_workload: pop_back count mismatch");

   elapsed += bench::measure_ms([&]() { vec.clear(); });

   bench::verify(vec.empty(), "vector_workload: not empty after clear");
   return elapsed;
}

}  // namespace perf