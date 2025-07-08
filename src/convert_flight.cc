#include <string>
#include "matrix.cc"

using namespace std;

tuple<Matrix*, Matrix*> createFlightMatrix(vector<vector<string>> csv) {
  std::size_t nr = csv.size();

  auto x = new Matrix(nr, 9);
  // last column is y-value
  auto y = new Matrix(nr, 1);

  for (size_t i = 0; i < csv.size(); i++) {
    auto line = csv[i];
    auto offset = i * x->nc;

    tm date;
    strptime(line[0].c_str(), "%d-%m-%Y", &date);
    x->data[offset + 0] = date.tm_year + 1900;
    x->data[offset + 1] = date.tm_mon + 1;
    x->data[offset + 2] = date.tm_mday;

    float code = stof(line[3]);
    x->data[offset + 3] = code;

    uint hours;
    uint minutes;
    // dep
    sscanf(line[4].c_str(), "%d:%d", &hours, &minutes);
    x->data[offset + 4] = hours;
    x->data[offset + 5] = minutes;
    // arr
    sscanf(line[8].c_str(), "%d:%d", &hours, &minutes);
    x->data[offset + 6] = hours;
    x->data[offset + 7] = minutes;

    // time taken
    sscanf(line[6].c_str(), "%dh %dm", &hours, &minutes);
    x->data[offset + 7] = hours;
    x->data[offset + 8] = minutes;

    // we need to manually put this stuff together
    string price = line[10].substr(1).append(".").append(line[11].substr(0, 3));
    float fPrice = stof(price);

    y->data[i] = fPrice;
  }

  return {x, y};
}