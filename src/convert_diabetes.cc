#include <string>
#include "matrix.cc"

using namespace std;

tuple<Matrix*, Matrix*> createDiabetesMatrix(vector<vector<string>> csv) {
  std::size_t nr = csv.size();

  auto x = new Matrix(nr, 8);
  // last column is y-value
  auto y = new Matrix(nr, 1);

  for (size_t i = 0; i < csv.size(); i++) {
    auto line = csv[i];
    auto offset = i * x->nc;

    float gender = line[0] == "Female" ? 0 : 1;
    float age = stof(line[1]);
    float hypertension = stof(line[2]);
    float heartDisease = stof(line[3]);

    string smokingHistoryStr = line[4];
    bool smokingCurrent = smokingHistoryStr == "current";
    bool smokingEver = smokingHistoryStr == "ever";

    float bmi = stof(line[5]);
    float hbA1cLevel = stof(line[6]);
    float bloodGlucoseLevel = stof(line[7]);
    float hasDiabetes = stof(line[8]);

    x->data[offset + 0] = gender;
    x->data[offset + 1] = bmi;
    x->data[offset + 2] = hypertension;
    x->data[offset + 3] = heartDisease;
    x->data[offset + 4] = (smokingCurrent || smokingEver) ? 1 : 0;
    x->data[offset + 5] = hbA1cLevel;
    x->data[offset + 6] = bloodGlucoseLevel;
    x->data[offset + 7] = hasDiabetes;

    y->data[i] = age;
  }

  return {x, y};
}