#pragma once

#include <atomic>
#include <cstddef>

#include "../../utils/bench_engine.hpp"

namespace perf::ops {

template <typename ListType>
void list_setup(ListType& list, int total_elements) {
   for (int i = 0; i < total_elements; ++i) {
      list.push_back(i);
   }
}

template <typename ListType>
double list_push_front(int num_threads, int total_elements) {
   ListType list;

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int val = start; val < end; ++val) {
             list.push_front(val);
          }
       });

   bench::verify(list.size() == static_cast<size_t>(total_elements),
                 "list_push_front: size mismatch");
   return elapsed;
}

template <typename ListType>
double list_push_back(int num_threads, int total_elements) {
   ListType list;

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int val = start; val < end; ++val) {
             list.push_back(val);
          }
       });

   bench::verify(list.size() == static_cast<size_t>(total_elements),
                 "list_push_back: size mismatch");
   return elapsed;
}

template <typename ListType>
double list_contains(const ListType& list, int num_threads,
                     int total_elements) {
   const int kTotalSearches = 60;
   int step = total_elements / kTotalSearches;
   std::atomic<int> total_found{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, kTotalSearches, [&](int start, int end) {
          int local_found = 0;
          for (int i = start; i < end; ++i) {
             if (list.contains(i * step)) {
                ++local_found;
             }
          }
          total_found.fetch_add(local_found, std::memory_order_relaxed);
       });

   bench::verify(total_found.load() == kTotalSearches,
                 "list_contains: found count mismatch");
   return elapsed;
}

template <typename ListType>
double list_pop_front(int num_threads, int total_elements) {
   ListType list;
   list_setup(list, total_elements);

   std::atomic<size_t> total_popped{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             if (list.pop_front()) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(total_elements),
                 "list_pop_front: popped count mismatch");
   bench::verify(list.empty(), "list_pop_front: container not empty");
   return elapsed;
}

template <typename ListType>
double list_pop_back(int num_threads, int total_elements) {
   ListType list;
   list_setup(list, total_elements);

   std::atomic<size_t> total_popped{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             if (list.pop_back()) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(total_elements),
                 "list_pop_back: popped count mismatch");
   bench::verify(list.empty(), "list_pop_back: container not empty");
   return elapsed;
}

template <typename ListType>
double list_remove(int num_threads, int total_elements) {
   ListType list;
   list_setup(list, total_elements);

   const int kTotalRemovals = 60;
   int step = total_elements / kTotalRemovals;

   double elapsed = bench::measure_parallel_chunks(
       num_threads, kTotalRemovals, [&](int start, int end) {
          for (int i = start; i < end; ++i) {
             list.remove(i * step);
          }
       });

   bench::verify(
       list.size() == static_cast<size_t>(total_elements - kTotalRemovals),
       "list_remove: size mismatch");
   return elapsed;
}

}  // namespace perf::ops