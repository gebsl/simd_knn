#include <time.h>
#include <cmath>
#include "convert_diabetes.cc"
#include "convert_flight.cc"
#include "csv.cc"
#include "matrix.cc"

#include "hwy/aligned_allocator.h"
#include "hwy/base.h"
#include "hwy/contrib/algo/transform-inl.h"
#include "hwy/highway.h"

#define K 5
#define MAX_TRAIN_ITEMS (size_t)1e9
// #define WITH_SIMD
#define WITH_ALIGNMENT

#define WITH_FLIGHT_DATA

using namespace std;
using hVec = decltype(hn::Zero(d));

float square(float value) {
  return pow(value, 2);
}

float predictItemSeq(Matrix* trainX,
                     Matrix* trainY,
                     float* predItem,
                     uint k = K) {
  // initialize our k min values with max float
  // for our initial size we add 1, as each loop may add a new item
  auto initVecSize = k;
  auto minValues = vector<float>(initVecSize, __FLT_MAX__);
  auto minIndices = vector<uint>(initVecSize, -1);

  auto rowPtr = trainX->data;
  auto endRowPtr = rowPtr + (trainX->nr * trainX->nc);
  auto itemIdx = 0;

  for (; rowPtr < endRowPtr; rowPtr += trainX->nc, itemIdx++) {
    auto colPtr = rowPtr;
    auto predPtr = predItem;
    // here we only go until the original number of columns
    // to not process too much
    auto endColPtr = colPtr + trainX->originalNc;
    auto sum = 0.0;

    for (; colPtr < endColPtr; colPtr++, predPtr++) {
      auto diff = *colPtr - *predPtr;
      sum += square(diff);
    }

    // if value is smaller than last item of list
    if (sum < minValues.at(k - 1)) {
      minValues.push_back(sum);
      minIndices.push_back(itemIdx);

      auto [v1, v2] = cosort(minValues, minIndices);
      minValues = v1;
      minIndices = v2;

      minValues.resize(k);
      minIndices.resize(k);
    }
  }

  // in our minIndices we now have all indices that are found to be minimal
  float predictedVal = 0;
  for (uint i = 0; i < k; i++) {
    // get index
    predictedVal += *(trainY->data + minIndices.at(i));
  }

  return predictedVal / (float)k;
}

vector<float> predictSeq(Matrix* trainX,
                         Matrix* trainY,
                         Matrix* predX,
                         uint k = K) {
  auto res = vector<float>(predX->nr);

  for (uint i = 0; i < predX->nr; i++) {
    auto predItem = predX->data + i * predX->nc;
    res[i] = predictItemSeq(trainX, trainY, predItem, k);
  }

  return res;
}

float predictItemSimd(Matrix* trainX,
                      Matrix* trainY,
                      float* predItem,
                      uint k = K) {
  auto beginPtr = trainX->data;
  auto dataPtr = beginPtr;
  auto endPtr = dataPtr + trainX->nc;

  // initialize our k min values with max float
  // for our initial size we add SIMD_SIZE, as each loop may add up to N new
  // items
  auto initVecSize = k;
  auto minValues = vector<float>(initVecSize, __FLT_MAX__);
  auto maxMinVec = hn::Set(d, __FLT_MAX__);
  auto minIndices = vector<uint>(initVecSize, -1);

  for (; dataPtr < endPtr; dataPtr += N) {
    auto innerPtr = dataPtr;
    auto innerEndPtr = innerPtr + (trainX->nr * trainX->nc);

    auto predPtr = predItem;
    auto sumVec = hn::Zero(d);

    for (; innerPtr < innerEndPtr; innerPtr += trainX->nc, predPtr++) {
      // [feature1, feature1, feature1, ..., feature1]
      auto predVec = hn::Set(d, *predPtr);
      // everything is feature 1: [item1, item2, item3, ... itemN]

#ifdef WITH_ALIGNMENT
      // due to padding, we ensure alignment
      auto dataVec = hn::Load(d, innerPtr);
#else
      auto dataVec = hn::LoadU(d, innerPtr);
#endif

      auto diff = dataVec - predVec;
      // square
      sumVec += diff * diff;
    }

    // now check, if any of the elements is smaller than
    // the biggest amongst our min values
    auto ltMask = hn::detail::BitsFromMask(sumVec < maxMinVec);
    bool changedLists = false;
    while (ltMask != 0) {
      // one of the items is obviously smaller than the maxMinVec
      // get index of this thing
      // this is a GCC builtin and counts the number of zeros
      // before the first one in this bitmask
      auto maskIdx = __builtin_ctz(ltMask);
      // calculate the data item's index
      auto dataItemIdx = dataPtr - beginPtr + maskIdx;
      // due to padding, it could happen that we are already in the padded
      // region we need to prevent this here
      if (HWY_LIKELY(dataItemIdx < trainX->originalNc)) {
        // if (HWY_UNLIKELY(dataItemIdx < trainX->originalNc)) {
        minIndices.push_back(dataItemIdx);

        auto value = hn::ExtractLane(sumVec, maskIdx);
        minValues.push_back(value);

        changedLists = true;
      }

      // set the found bit to 0
      ltMask ^= (1 << maskIdx);
    }

    if (changedLists) {
      auto [v1, v2] = cosort(minValues, minIndices);
      minValues = v1;
      minIndices = v2;

      minValues.resize(k);
      minIndices.resize(k);

      // set maxMinVec as the last element of our vector
      maxMinVec = hn::Set(d, minValues.at(k - 1));
    }
  }

  // in our minIndices we now have all indices that are found to be minimal
  float predictedVal = 0;
  for (uint i = 0; i < k; i++) {
    // get index
    predictedVal += *(trainY->data + minIndices.at(i));
  }

  return predictedVal / (float)k;
}

vector<float> predictSimd(Matrix* trainX,
                          Matrix* trainY,
                          Matrix* predX,
                          uint k = K) {
  auto res = vector<float>(predX->nr);

  for (uint i = 0; i < predX->nr; i++) {
    auto predItem = predX->data + i * predX->nc;
    res[i] = predictItemSimd(trainX, trainY, predItem, k);
  }

  return res;
}

int main(int argc, char* argv[]) {
// TRAINING
// read CSV file
#ifdef WITH_FLIGHT_DATA
  auto csv = readCsv("flights_economy.csv");
#else
  auto csv = readCsv("diabetes_prediction_dataset.csv");
#endif
#ifdef MAX_TRAIN_ITEMS
  csv = vector<vector<string>>(csv.begin(),
                               csv.begin() + min(csv.size(), MAX_TRAIN_ITEMS));
#endif

#ifdef WITH_FLIGHT_DATA
  auto [dataX, dataY] = createFlightMatrix(csv);
#else
  auto [dataX, dataY] = createDiabetesMatrix(csv);
#endif

  // TODO: normalize each feature for better results

  // PREDICTION
#ifdef WITH_FLIGHT_DATA
  auto csvPred = readCsv("flights_economy.pred.csv");
#else
  auto csvPred = readCsv("diabetes_prediction_dataset.pred.csv");
#endif

#ifdef WITH_FLIGHT_DATA
  auto [dataXPred, dataYTrue] = createFlightMatrix(csvPred);
#else
  auto [dataXPred, dataYTrue] = createDiabetesMatrix(csvPred);
#endif

#ifdef WITH_SIMD
  // for prediction we transpose our matrix, as it allows for more efficient
  // processing
  // it's safe to exclude transposing out of our time measurement
  // as transposing only needs to be done once for all training data
  // it does not matter, how many predictions we do afterwards
  auto dataXT = transpose(dataX);
#endif
  struct timeval t0, t1;
  gettimeofday(&t0, NULL);

  printf("Predicting ...\n");

#ifdef WITH_SIMD
  auto predictions = predictSimd(dataXT, dataY, dataXPred);
#else
  auto predictions = predictSeq(dataX, dataY, dataXPred);
#endif

  gettimeofday(&t1, NULL);
  float runSeconds = t1.tv_sec - t0.tv_sec + 1e-6 * (t1.tv_usec - t0.tv_usec);

  string type = "SEQ";
#ifdef WITH_SIMD
  type = "SIMD";
#endif

  printf("%s Runtime: %.6f ms\n", type.c_str(), runSeconds * 1e3);

  // plot raw results
  for (uint i = 0; i < dataYTrue->nr; i++) {
    printf("[%u], pred: %f, true: %f\n", i, predictions.at(i),
           *(dataYTrue->data + i));
  }
  printf("Prediction done\n");
}