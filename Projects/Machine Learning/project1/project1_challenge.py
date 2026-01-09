# EECS 445 - Fall 2024
# Project 1 - project1.py

import numpy as np
import numpy.typing as npt
import pandas as pd
import yaml

from helper import *
from matplotlib import pyplot as plt
from sklearn import metrics
from sklearn.kernel_ridge import KernelRidge
from sklearn.linear_model import LogisticRegression
from sklearn.model_selection import StratifiedKFold
from sklearn.preprocessing import MinMaxScaler
from sklearn.utils import resample
from sklearn.impute import KNNImputer
from sklearn.feature_selection import VarianceThreshold


config = yaml.load(open("config.yaml"), Loader=yaml.SafeLoader)
seed = config["seed"]
np.random.seed(seed)


def generate_feature_vector_challenge(df: pd.DataFrame) -> dict[str, float]:
    """
    Reads a dataframe containing all measurements for a single patient
    within the first 48 hours of the ICU admission, and convert it into
    a feature vector.

    Args:
        df: dataframe with columns [Time, Variable, Value]

    Returns:
        a dictionary of format {feature_name: feature_value}
        for example, {'Age': 32, 'Gender': 0, 'max_HR': 84, ...}
    """
    static_variables = config["static"]
    timeseries_variables = config["timeseries"]
    # TODO: 1) Replace unknown values with np.nan (DONE!)
    # NOTE: pd.DataFrame.replace() may be helpful here, refer to documentation for details
    df = df.replace(-1.0, np.nan)

    # Extract time-invariant and time-varying features (look into documentation for pd.DataFrame.iloc)
    static, timeseries = df.iloc[0:5], df.iloc[5:]
    feature_dict = {}


    # TODO: 2) extract raw values of time-invariant variables into feature dict (DONE!)

    #I added one hot encoding for the categorical variable 'ICUType' and Gender
    for index, row in static.iterrows():
        if row['Variable'] == 'ICUType':
            if row['Value'] == 1:
                feature_dict['ICUType_1'] = 1
                feature_dict['ICUType_2'] = 0
                feature_dict['ICUType_3'] = 0
                feature_dict['ICUType_4'] = 0
            elif row['Value'] == 2:
                feature_dict['ICUType_1'] = 0
                feature_dict['ICUType_2'] = 1
                feature_dict['ICUType_3'] = 0
                feature_dict['ICUType_4'] = 0
            elif row['Value'] == 3:
                feature_dict['ICUType_1'] = 0
                feature_dict['ICUType_2'] = 0
                feature_dict['ICUType_3'] = 1
                feature_dict['ICUType_4'] = 0
            elif row['Value'] == 4:
                feature_dict['ICUType_1'] = 0
                feature_dict['ICUType_2'] = 0
                feature_dict['ICUType_3'] = 0
                feature_dict['ICUType_4'] = 1
        elif row['Variable'] == 'Gender':
            if row['Value'] == 0:
                feature_dict['Female'] = 1
                feature_dict['Male'] = 0
            elif row['Value'] == 1:
                feature_dict['Female'] = 0
                feature_dict['Male'] = 1
        else: 
            feature_dict[row['Variable']] = row['Value']


    # Will use split the data into two 24 hour windows in the ICU
    timeseries['Hours'] = timeseries['Time'].apply(lambda t: int(t.split(":")[0]))
    timeseries_0_24 = timeseries[(timeseries['Hours'] > 0) & (timeseries['Hours'] <= 24)]
    timeseries_24_48 = timeseries[(timeseries['Hours'] > 24) & (timeseries['Hours'] <= 48)]
    # TODO  3) extract max (try with mean and min later) of time-varying variables into feature dict (DONE!)
    
    for variable in timeseries_variables:
        labelcount = len(timeseries_0_24[timeseries_0_24['Variable'] == variable])
        if labelcount == 0:
            feature_dict[f'max_24{variable}'] = np.nan
        else:
            feature_dict[f'max_24{variable}'] = timeseries_0_24.loc[timeseries_0_24['Variable'] == variable, 'Value'].mean()
    

    for variable in timeseries_variables:
        labelcount = len(timeseries_24_48[timeseries_24_48['Variable'] == variable])
        if labelcount == 0:
            feature_dict[f'max_48{variable}'] = np.nan
        else:
            feature_dict[f'max_48{variable}'] = timeseries_24_48.loc[timeseries_24_48['Variable'] == variable, 'Value'].mean()


    

    return feature_dict


def impute_missing_values_challenge(X: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    """
    For each feature column, impute missing values  (np.nan) with the
    population mean for that feature.

    Args:
        X: (N, d) matrix. X could contain missing values
    
    Returns:
        X: (N, d) matrix. X does not contain any missing values
    """
    # TODO: implement this function according to spec (DONE!)

  
    #imputer = KNNImputer(n_neighbors=30)
    imputer = KNNImputer(n_neighbors=40)
    X_imputed = imputer.fit_transform(X)

    return X_imputed


def normalize_feature_matrix_challenge(X: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    """
    For each feature column, normalize all values to range [0, 1].

    Args:
        X: (N, d) matrix.
    
    Returns:
        X: (N, d) matrix. Values are normalized per column.
    """
    # TODO: implement this function according to spec (DONE!)
    # NOTE: sklearn.preprocessing.MinMaxScaler may be helpful

    # Removing Low Variance Features
    selector = VarianceThreshold(threshold=0.15)
    X = selector.fit_transform(X)

    scaler = MinMaxScaler()
    X = scaler.fit_transform(X)

    


    return X



def performance(
    clf_trained: KernelRidge | LogisticRegression,
    X: npt.NDArray[np.float64],
    y_true: npt.NDArray[np.int64],
    metric: str = "accuracy",
    bootstrap: bool=True
) -> tuple[np.float64, np.float64, np.float64] | np.float64:
    """
    Calculates the performance metric as evaluated on the true labels
    y_true versus the predicted scores from clf_trained and X, using 1,000 
    bootstrapped samples of the test set if bootstrap is set to True. Otherwise,
    returns single sample performance as specified by the user. Note: you may
    want to implement an additional helper function to reduce code redundancy.
    
    Args:
        clf_trained: a fitted instance of sklearn estimator 
        X : (n,d) np.array containing features
        y_true: (n,) np.array containing true labels
        metric: string specifying the performance metric (default='accuracy'
                other options: 'precision', 'f1_score', 'auroc', 'average_precision', 
                'sensitivity', and 'specificity')
    Returns:
        if bootstrap is True: the median performance and the empirical 95% confidence interval in np.float64
        if bootstrap is False: peformance 
    """
    # TODO: Implement this function
    # This is an optional but VERY useful function to implement.
    # See the sklearn.metrics documentation for pointers on how to implement
    # the requested metrics.

    if(bootstrap == True):
        return boot_perf(clf_trained, X, y_true, metric)

    elif(bootstrap == False):
        return regular_perf(clf_trained, X, y_true, metric)


def regular_perf(
    clf: KernelRidge | LogisticRegression,
    X: npt.NDArray[np.float64],
    y_true: npt.NDArray[np.int64],
    metric: str = "accuracy",
) -> np.float64:
    
    #Step 1 (Find the (which side) and (distance) of observations wrt to hyperplane using decision_function(X).)
    
    #Step 2 (Find the actual predicted values for X, store in array y_pred)
    y_pred = clf.predict(X)

    if type(clf) == KernelRidge:
        y_pred[y_pred < 0] = -1
        y_pred[y_pred >= 0] = 1


    #Step 3 (Create Confusion Matrix using sklearn.metrics.confusion_matrix(y_true, y_pred, labels = [-1, 1])
    tn, fp, fn, tp = metrics.confusion_matrix(y_true, y_pred, labels=[-1,1]).ravel()

    #Step 4 (Find the metrics using the Confusion Matrix, use sklearn.metrics.roc_auc_score for AUROC)
    if metric == "accuracy":
        return metrics.accuracy_score(y_true, y_pred)
    elif metric == "precision":
        return metrics.precision_score(y_true, y_pred, zero_division=0.0)
    elif metric == "f1_score":
        return metrics.f1_score(y_true, y_pred, zero_division=0.0)
    elif metric == "auroc":
        if type(clf) == LogisticRegression:
            return metrics.roc_auc_score(y_true, clf.decision_function(X))
        else:
            return metrics.roc_auc_score(y_true, clf.predict(X))
    elif metric == "average_precision":
        if type(clf) == LogisticRegression:
            return metrics.average_precision_score(y_true, clf.decision_function(X))
        else:
            return metrics.average_precision_score(y_true, clf.predict(X))
    elif metric == "sensitivity":
        return (tp)/(tp + fn)
    elif metric == "specificity":
        return (tn)/(tn + fp)


def boot_perf(
    clf: KernelRidge | LogisticRegression,
    X: npt.NDArray[np.float64],
    y_true: npt.NDArray[np.int64],
    metric: str = "accuracy",
) -> tuple[np.float64, np.float64, np.float64]:
    
    #Step 1 (Create an array to store the 1000 performance metrics)
    bootstrap_results = np.zeros(1000)

    #Step 1 (Create a loop that runs 1000 times)
    for i in range(1000):
        X_sample, y_sample = resample(X, y_true)
        
        y_pred = clf.predict(X_sample)

        if type(clf) == KernelRidge:
            y_pred[y_pred < 0] = -1
            y_pred[y_pred >= 0] = 1

        tn, fp, fn, tp = metrics.confusion_matrix(y_sample, y_pred, labels=[-1,1]).ravel()

        if metric == "accuracy":
            bootstrap_results[i] = metrics.accuracy_score(y_sample, y_pred)
        elif metric == "precision":
            bootstrap_results[i] = metrics.precision_score(y_sample, y_pred, zero_division=0.0)
        elif metric == "f1_score":
            bootstrap_results[i] = metrics.f1_score(y_sample, y_pred, zero_division=0.0)
        elif metric == "auroc":
            if type(clf) == LogisticRegression:
                bootstrap_results[i] = metrics.roc_auc_score(y_sample, clf.decision_function(X_sample))
            else:
                bootstrap_results[i] = metrics.roc_auc_score(y_sample, clf.predict(X_sample))
        elif metric == "average_precision":
            if type(clf) == LogisticRegression:
                bootstrap_results[i] = metrics.average_precision_score(y_sample, clf.decision_function(X_sample))
            else:
                bootstrap_results[i] = metrics.average_precision_score(y_sample, clf.predict(X_sample))
        elif metric == "sensitivity":
            bootstrap_results[i] = (tp)/(tp + fn)
        elif metric == "specificity":
            bootstrap_results[i] = (tn)/(tn + fp)
        
    median = np.median(bootstrap_results)
    two_point_five = np.percentile(bootstrap_results, 2.5)
    ninety_seven_point_five = np.percentile(bootstrap_results, 97.5)

    return(median, (two_point_five, ninety_seven_point_five))


def cv_performance(
    clf: KernelRidge | LogisticRegression,
    X: npt.NDArray[np.float64],
    y: npt.NDArray[np.int64],
    metric: str = "accuracy",
    k: int = 5,
) -> tuple[float, float, float]:
    """
    Splits the data X and the labels y into k-folds and runs k-fold
    cross-validation: for each fold i in 1...k, trains a classifier on
    all the data except the ith fold, and tests on the ith fold.
    Calculates the k-fold cross-validation performance metric for classifier
    clf by averaging the performance across folds.
    
    Args:
        clf: an instance of a sklearn classifier
        X: (n,d) array of feature vectors, where n is the number of examples
           and d is the number of features
        y: (n,) vector of binary labels {1,-1}
        k: the number of folds (default=5)
        metric: the performance metric (default='accuracy'
             other options: 'precision', 'f1_score', 'auroc', 'average_precision',
             'sensitivity', and 'specificity')
    
    Returns:
        a tuple containing (mean, min, max) 'cross-validation' performance across the k folds
    """
    # TODO: Implement this function

    # NOTE: You may find the StratifiedKFold from sklearn.model_selection
    # to be useful

    #Step 1 (Use sklearn.model selection.StratifiedKFold(), also initialize an array to store the 5 metric values)
    skf = StratifiedKFold(n_splits=k)
    metric_array = np.zeros(k)

    #Step 2 (Iterate through the folds training 5 models using different data sets. Getting the performance of each)
    for i, (train_index, test_index) in enumerate(skf.split(X,y)):
        k_model = clf
        k_model.fit(X[train_index], y[train_index])
        metric_array[i] = performance(k_model, X[test_index], y[test_index], metric, bootstrap=False)
    

    #Step 3 (Using the performances (in an array) find the average, min, and max)
    average = np.mean(metric_array)
    min = np.min(metric_array)
    max = np.max(metric_array)

    # TODO: Return the average, min,and max performance scores across all fold splits in a size 3 tuple.
    performance_tuple = (average, min, max)
    return performance_tuple


def select_param_logreg(
    X: npt.NDArray[np.float64],
    y: npt.NDArray[np.int64],
    metric: str = "accuracy",
    k: int = 5,
    C_range: list[float] = [pow(10, -3), pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1), pow(10, 2), pow(10, 3)],
    penalties: list[str] = ["l2", "l1"],
) -> tuple[float, str]:
    """
    Sweeps different settings for the hyperparameter of a logistic regression,
    calculating the k-fold CV performance for each setting on X, y.
    
    Args:
        X: (n,d) array of feature vectors, where n is the number of examples
        and d is the number of features
        y: (n,) array of binary labels {1,-1}
        k: the number of folds (default=5)
        metric: the performance metric for which to optimize (default='accuracy',
             other options: 'precision', 'f1_score', 'auroc', 'average_precision', 'sensitivity',
             and 'specificity')
        C_range: an array with C values to be searched over
        penalties: a list of strings specifying the type of regularization penalties to be searched over
    
    Returns:
        The hyperparameters for a logistic regression model that maximizes the
        average k-fold CV performance.
    """
    # TODO: Implement this function
    # NOTE: You should be using your cv_performance function here
    # to evaluate the performance of each logistic regression classifier

    #Step 1 (Create two lists to store each (C, penalty) pair and the corresponding average k-fold CV performance)
    hyperparameters = []
    avg_perfomance = []

    #Step 2 (Iterate over the C_range and penalties, each time creating a new logistic_regression instance)
    for C_val in C_range:
        for penalty_val in penalties:
            model = LogisticRegression(penalty=penalty_val, C=C_val, class_weight={-1: 1, 1: 5}, solver='liblinear', fit_intercept=False, random_state=seed)

            #Does k fold cross validation using model with given hyperparameters (C_val, penalty_val)
            model_values = cv_performance(model, X, y, metric, k)

            avg_perfomance.append(model_values[0])
            hyperparameters.append((C_val, penalty_val))


    best_index = avg_perfomance.index(max(avg_perfomance))

    return hyperparameters[best_index]



def Question2c(X: npt.NDArray[np.float64], y: npt.NDArray[np.int64], metrics: list[str]) -> None:

    #Creating lists for C_value, penalty, and performance
    C_values = []
    penalties = []
    performances = []

    #Iterate through the metrics using selectparamlogreg storing the values in a list of tuples
    for metric_type in metrics:
        clf = LogisticRegression(penalty = "l1", C = 1.0, class_weight={-1: 1, 1: 5}, solver='liblinear', fit_intercept=False, random_state=seed)
        performance = cv_performance(clf, X, y, metric_type)

        C_values.append(1.0)
        penalties.append("l1")
        performances.append(performance)

    df = pd.DataFrame({
        "Performance Measures": metrics,
        "C": C_values,
        "Penalty": penalties,
        "Mean (Min, Max) CV Performance": performances
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print(df)



def main() -> None:
    print(f"Using Seed={seed}")
    # Read data
    # NOTE: READING IN THE DATA WILL NOT WORK UNTIL YOU HAVE FINISHED
    #       IMPLEMENTING generate_feature_vector, impute_missing_values AND normalize_feature_matrix
    X_train, y_train, X_test, feature_names = get_challenge_data()
    print(X_train.shape)

    metric_challenge = [
        "f1_score",
        "auroc"
    ]

    best_model = LogisticRegression(penalty = "l1", C = 1.0, class_weight={-1: 1, 1: 5}, solver='liblinear', fit_intercept=False, random_state=seed)
    best_model.fit(X_train, y_train)

    Question2c(X_train, y_train, metric_challenge)

    y_pred = best_model.predict(X_test)
    y_prob = best_model.decision_function(X_test)

    y_pred = y_pred.astype(int)

    generate_challenge_labels(y_pred, y_prob, "zhujon")
    # NOTE: It is highly recomended that you create functions for each
    #       sub-question/question to organize your code!

    # Read challenge data
    # TODO: Question 5: Apply a classifier to heldout features, and then use
    #       generate_challenge_labels to print the predicted labels
    # X_challenge, y_challenge, X_heldout, feature_names = get_challenge_data()


if __name__ == "__main__":
    main()


