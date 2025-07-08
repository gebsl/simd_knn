#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

vector<vector<string>> readCsv(string filename) {
  ifstream file(filename);
  vector<vector<string>> res;

  if (!file.is_open()) {
    return res;
  }

  string line;

  // throw away headers
  getline(file, line);

  while (getline(file, line)) {
    stringstream ss(line);
    string field;
    vector<string> row;

    while (getline(ss, field, ',')) {
      row.push_back(field);
    }

    res.push_back(row);
  }

  file.close();
  return res;
}