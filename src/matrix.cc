#pragma once

#include "hwy/aligned_allocator.h"
#include "hwy/base.h"
#include "hwy/highway.h"

#include <sys/time.h>
#include <time.h>

#include <numeric>

// Highway ops reside here; ADL does not find templates nor builtins.
namespace hn = hwy::HWY_NAMESPACE;
// declare necessary types for Highway
const hn::ScalableTag<float> d;
const size_t N = hn::Lanes(d);

/**
 * This is an implementation of a padded matrix
 * This means that "nc" is a multiple of N
 */
class Matrix {
 public:
  intptr_t originalNc;

  intptr_t nc;
  intptr_t nr;
  // hwy::AlignedFreeUniquePtr<float[]> data;
  float* data;

 public:
  Matrix(intptr_t nr, intptr_t nc) {
    if (nr == 0 || nc == 0) {
      fprintf(stderr, "Matrix with size 0 is not allowed\n");
      exit(-1);
    }

    this->nr = nr;

    this->originalNc = nc;
    // Set the next multiple of N as the new nc
    this->nc = N * ceil((float)nc / (float)N);

    alignedMalloc();
  }

  ~Matrix() {
    printf("Freeing matrix data pointer");
    free(this->data);
  }

  void alignedMalloc() {
    size_t alignment = N * sizeof(float);
    // printf("Aligning to %lu bytes\n", alignment);

    // TODO: why does the linker fail here?
    // matrix->data = hwy::AllocateAligned<float>(matrix->nr * matrix->nc);
    // hwy::AllocateAligned<float>(matrix->nr * matrix->nc);
    size_t sizeBytes = this->nr * this->nc * sizeof(float);
    if (posix_memalign((void**)&(this->data), alignment, sizeBytes)) {
      fprintf(stderr, "matrixAlloc: posix_memalign failed\n");
      exit(-1);
    }

    // initialize everything with 0
    // as we don't expect from the consumer of this matrix
    // to do this
    memset(this->data, 0, sizeBytes);
  }
};

// https://stackoverflow.com/a/17074810
template <typename T, typename Compare>
std::vector<std::size_t> getSortPermutation(const std::vector<T>& vec,
                                            const Compare& compare) {
  std::vector<std::size_t> p(vec.size());
  std::iota(p.begin(), p.end(), 0);
  std::sort(p.begin(), p.end(), [&](std::size_t i, std::size_t j) {
    return compare(vec[i], vec[j]);
  });
  return p;
}

template <typename T>
std::vector<T> applySortPermutation(const std::vector<T>& vec,
                                    const std::vector<std::size_t>& p) {
  std::vector<T> sortedVec(vec.size());
  std::transform(p.begin(), p.end(), sortedVec.begin(),
                 [&](std::size_t i) { return vec[i]; });

  return sortedVec;
}

template <typename T>
std::tuple<std::vector<float>, std::vector<T>> cosort(
    const std::vector<float>& vec1,
    const std::vector<T>& vec2) {
  auto p = getSortPermutation(vec1, std::less<float>());

  auto sortedVectorA = applySortPermutation(vec1, p);
  auto sortedVectorB = applySortPermutation(vec2, p);

  return {sortedVectorA, sortedVectorB};
}

Matrix* transpose(Matrix* a) {
  auto aT = new Matrix(a->originalNc, a->nr);

  for (uint i = 0; i < a->nr; i++) {
    // only copy data up to originalNc
    for (uint j = 0; j < a->originalNc; j++) {
      aT->data[j * aT->nc + i] = a->data[i * a->nc + j];
    }
  }

  return aT;
}