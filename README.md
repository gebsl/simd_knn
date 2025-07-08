## SIMD KNN

**Note:** This is a prototypical implementation that was created in the course of a university project.

This project implements a k-nearest-neighbour (KNN) learner with SIMD instructions.
The learner is based on a regression model and employs a mean-squared-error distance to find `k` candiates for predicting the output value (see also: https://scikit-learn.org/stable/modules/neighbors.html#nearest-neighbors-regression). Also, it uses brute-force computation of all possible distances without employing additional processing such as a KD-tree or similar.

The following datasets were used for train/prediction: 
* (1): https://www.kaggle.com/datasets/iammustafatz/diabetes-prediction-dataset
* (2): https://www.kaggle.com/datasets/shubhambathwal/flight-price-prediction?select=economy.csv

Dataset (1) describes medical data and health conditions and was intially intended to predict whether the person has diabetes or not. In this project, as we are using a regression model, we use the data set to predict the person's age from the remaining data points.

Dataset (2) describes various flight data including their ticket prices (which should be estimated by the learner).

Each dataset is split in a main file (training data) and a prediction file (with file-extension `pred.csv`). Training data is used to "learn", prediction data is used to compare predicted values to actual values.

It has to be mentioned that one can see that the model indeed learns from the data, however prediction accuracy varies. This may be mostly to the missing data normalization. As SIMD implementation of data normalization is not really insightful, it has been omitted.

Note: No validity-check of the model with an established library (such as `sklearn`) has been undertaken.

The implementation uses padded matrices, such that aligned loads are used by default.

### C definitions

There are a couple of definitions that can be used at compile time to configure the project:

* `K`: This hyperparameter specifies how many of the nearest data samples are used for regression. A good starting value is `5`.
* `MAX_TRAIN_ITEMS`: The maximum amount of training items to be used (to limit computation time).
* `WITH_SIMD`: Use SIMD instructions (if not defined, sequential versions of functions are used).
* `WITH_ALIGNMENT`: Use aligned loads for data (otherwise access is unaligned).
* `WITH_FLIGHT_DATA`: By default dataset [1] is used. If `WITH_FLIGHT_DATA` is defined, dataset [2] is used.

## Build

Please use the attached `build.sh` file and run it in `bash` like:

```bash
./build.sh main
```

`main` is the desired C file to be used for compilation. The script will output a binary `main` and intermediate files (i.e. `main.s` containing Intel assembly code).

## Run

Start the application from shell:

```bash
./dist/main
```

The application does not support any command line arguments and will print its result to STDOUT.

---

## Performance analysis

Hyperparameters: 

* k=5

### System information

* Architecture: x86_64
* Processor: Intel 10th Gen (Intel Core i5-10310U)
* Vector extensions: up to AVX2
* g++: 14.2.0 on Ubuntu 25.04
* Library used: Google Highway (libhwy-dev@1.2.0)

### Diabetes Prediction Data

* SEQ: 53.64 ms
* SIMD: 4.72 ms

SIMD -> SEQ improvement by factor 11.36.

### Flight Data

* SEQ: 53.57 ms
* SIMD: 6.84 ms

SIMD -> SEQ improvement by factor 7.83.