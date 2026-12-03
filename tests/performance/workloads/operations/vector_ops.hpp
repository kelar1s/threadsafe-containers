#pragma once

#include <atomic>
#include <cassert>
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

   double elapsed = bench::measure_ms([&]() {
      bench::parallel_chunks(num_threads, total_elements,
                             [&](int start, int end) {
                                for (int i = start; i < end; ++i) {
                                   vec.push_back(i);
                                }
                             });
   });

   assert(vec.size() == static_cast<size_t>(total_elements));
   return elapsed;
}

template <typename VectorType>
double vector_get(const VectorType& vec, int num_threads, int total_elements) {
   std::atomic<long long> checksum{0};

   double elapsed = bench::measure_ms([&]() {
      bench::parallel_chunks(
          num_threads, total_elements, [&](int start, int end) {
             long long local_sum = 0;
             for (int i = start; i < end; ++i) {
                local_sum += vec.get(static_cast<size_t>(i));
             }
             checksum.fetch_add(local_sum, std::memory_order_relaxed);
          });
   });

   assert(checksum.load() >= 0);
   return elapsed;
}

template <typename VectorType>
double vector_set(VectorType& vec, int num_threads, int total_elements) {
   return bench::measure_ms([&]() {
      bench::parallel_chunks(num_threads, total_elements,
                             [&](int start, int end) {
                                for (int i = start; i < end; ++i) {
                                   vec.set(static_cast<size_t>(i), i + 1);
                                }
                             });
   });
}

template <typename VectorType>
double vector_pop_back(int num_threads, int total_elements) {
   VectorType vec;
   vector_setup(vec, total_elements);

   double elapsed = bench::measure_ms([&]() {
      bench::parallel_chunks(num_threads, total_elements,
                             [&](int start, int end) {
                                for (int i = start; i < end; ++i) {
                                   vec.pop_back();
                                }
                             });
   });

   assert(vec.empty());
   return elapsed;
}

}  // namespace perf::ops