#pragma once

#include <atomic>
#include <cstddef>

#include "../../utils/bench_engine.hpp"

namespace perf::ops {

template <typename VectorType>
void vector_setup(VectorType& vec, int total_elements) {
   for (int i = 0; i < total_elements; ++i) {
      vec.push_back(i);
   }
}

template <typename VectorType>
double vector_push_back(int num_threads, int total_elements) {
   VectorType vec;

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int i = start; i < end; ++i) {
             vec.push_back(i);
          }
       });

   bench::verify(vec.size() == static_cast<size_t>(total_elements),
                 "vector_push_back: size mismatch");

   long long actual_sum = 0;
   for (int i = 0; i < total_elements; ++i) {
      actual_sum += vec.get(static_cast<size_t>(i));
   }
   const long long expected_sum =
       static_cast<long long>(total_elements) * (total_elements - 1) / 2;
   bench::verify(actual_sum == expected_sum,
                 "vector_push_back: checksum mismatch");

   return elapsed;
}

template <typename VectorType>
double vector_get(const VectorType& vec, int num_threads, int total_elements) {
   std::atomic<long long> checksum{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          long long local_sum = 0;
          for (int i = start; i < end; ++i) {
             local_sum += vec.get(static_cast<size_t>(i));
          }
          checksum.fetch_add(local_sum, std::memory_order_relaxed);
       });

   const long long expected_sum =
       static_cast<long long>(total_elements) * (total_elements - 1) / 2;
   bench::verify(checksum.load() == expected_sum,
                 "vector_get: checksum mismatch");

   return elapsed;
}

template <typename VectorType>
double vector_set(VectorType& vec, int num_threads, int total_elements) {
   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int i = start; i < end; ++i) {
             vec.set(static_cast<size_t>(i), i + 1);
          }
       });

   long long actual_sum = 0;
   for (int i = 0; i < total_elements; ++i) {
      actual_sum += vec.get(static_cast<size_t>(i));
   }
   const long long expected_sum =
       static_cast<long long>(total_elements) * (total_elements + 1) / 2;
   bench::verify(actual_sum == expected_sum, "vector_set: checksum mismatch");

   return elapsed;
}

template <typename VectorType>
double vector_pop_back(int num_threads, int total_elements) {
   VectorType vec;
   vector_setup(vec, total_elements);

   std::atomic<size_t> total_popped{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             if (vec.pop_back()) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(total_elements),
                 "vector_pop_back: popped count mismatch");
   bench::verify(vec.empty(), "vector_pop_back: container not empty");
   return elapsed;
}

}  // namespace perf::ops