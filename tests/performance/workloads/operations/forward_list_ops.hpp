#pragma once

#include <atomic>
#include <cstddef>

#include "../../utils/bench_engine.hpp"

namespace perf::ops {

template <typename ListType>
void flist_setup(ListType& flist, int total_elements) {
   for (int i = 0; i < total_elements; ++i) {
      flist.push_front(i);
   }
}

template <typename ListType>
double flist_push_front(int num_threads, int total_elements) {
   ListType flist;

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          for (int val = start; val < end; ++val) {
             flist.push_front(val);
          }
       });

   bench::verify(flist.size() == static_cast<size_t>(total_elements),
                 "flist_push_front: size mismatch");
   return elapsed;
}

template <typename ListType>
double flist_contains(const ListType& flist, int num_threads,
                      int total_elements) {
   const int kTotalSearches = 60;
   int step = total_elements / kTotalSearches;
   std::atomic<int> total_found{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, kTotalSearches, [&](int start, int end) {
          int local_found = 0;
          for (int i = start; i < end; ++i) {
             if (flist.contains(i * step)) {
                ++local_found;
             }
          }
          total_found.fetch_add(local_found, std::memory_order_relaxed);
       });

   bench::verify(total_found.load() == kTotalSearches,
                 "flist_contains: found count mismatch");
   return elapsed;
}

template <typename ListType>
double flist_pop_front(int num_threads, int total_elements) {
   ListType flist;
   flist_setup(flist, total_elements);

   std::atomic<size_t> total_popped{0};

   double elapsed = bench::measure_parallel_chunks(
       num_threads, total_elements, [&](int start, int end) {
          size_t local_popped = 0;
          for (int i = start; i < end; ++i) {
             if (flist.pop_front()) {
                ++local_popped;
             }
          }
          total_popped.fetch_add(local_popped, std::memory_order_relaxed);
       });

   bench::verify(total_popped.load() == static_cast<size_t>(total_elements),
                 "flist_pop_front: popped count mismatch");
   bench::verify(flist.empty(), "flist_pop_front: container not empty");
   return elapsed;
}

}  // namespace perf::ops