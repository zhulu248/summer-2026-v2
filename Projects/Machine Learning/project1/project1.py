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


def generate_feature_vector(df: pd.DataFrame) -> dict[str, float]:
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
    for index, row in static.iterrows():
        feature_dict[row['Variable']] = row['Value']


   
    # TODO  3) extract max of time-varying variables into feature dict (DONE!)
    

    for variable in timeseries_variables:
        labelcount = len(timeseries[timeseries['Variable'] == variable])
        if labelcount == 0:
            feature_dict[f'max_{variable}'] = np.nan
        else:
            feature_dict[f'max_{variable}'] = timeseries.loc[timeseries['Variable'] == variable, 'Value'].max()

    return feature_dict


def impute_missing_values(X: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    """
    For each feature column, impute missing values  (np.nan) with the
    population mean for that feature.

    Args:
        X: (N, d) matrix. X could contain missing values
    
    Returns:
        X: (N, d) matrix. X does not contain any missing values
    """
    # TODO: implement this function according to spec (DONE!)

    X = X.T
     
    for row in X:
        mean = np.nanmean(row)
        row[np.isnan(row)] = mean

    X = X.T
    return X


def normalize_feature_matrix(X: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    """
    For each feature column, normalize all values to range [0, 1].

    Args:
        X: (N, d) matrix.
    
    Returns:
        X: (N, d) matrix. Values are normalized per column.
    """
    # TODO: implement this function according to spec (DONE!)
    # NOTE: sklearn.preprocessing.MinMaxScaler may be helpful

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
    C_range: list[float] = [],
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
    range_of_C = [pow(10, -3), pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1), pow(10, 2), pow(10, 3)]

    #Step 2 (Iterate over the C_range and penalties, each time creating a new logistic_regression instance)
    for C_val in range_of_C:
        for penalty_val in penalties:
            model = LogisticRegression(penalty=penalty_val, C=C_val, solver='liblinear', fit_intercept=False, random_state=seed)

            #Does k fold cross validation using model with given hyperparameters (C_val, penalty_val)
            model_values = cv_performance(model, X, y, metric, k)

            avg_perfomance.append(model_values[0])
            hyperparameters.append((C_val, penalty_val))


    best_index = avg_perfomance.index(max(avg_perfomance))

    return hyperparameters[best_index]


def plot_weight(
    X: npt.NDArray[np.float64],
    y: npt.NDArray[np.int64],
    C_range: list[float],
    penalties: list[str],
) -> None:
    """
    The funcion takes training data X and labels y, plots the L0-norm
    (number of nonzero elements) of the coefficients learned by a classifier
    as a function of the C-values of the classifier, and saves the plot.
    Args:
        X: (n,d) array of feature vectors, where n is the number of examples
        and d is the number of features
        y: (n,) array of binary labels {1,-1}
    
    Returns:
        None
    """

    print("Plotting the number of nonzero entries of the parameter vector as a function of C")

    for penalty in penalties:
        # elements of norm0 should be the number of non-zero coefficients for a given setting of C
        norm0 = []
        for C in C_range:
            # TODO Initialize clf according to C and penalty
            clf = LogisticRegression(penalty=penalty, C=C, solver='liblinear', fit_intercept=False, random_state=seed)
            # TODO Fit classifier with X and y
            clf.fit(X,y)
            # TODO: Extract learned coefficients/weights from clf into w
            # Note: Refer to sklearn.linear_model.LogisticRegression documentation
            # for attribute containing coefficients/weights of the clf object
            w = clf.coef_

            # TODO: Count number of nonzero coefficients/weights for setting of C
            #      and append count to norm0
            non_zero_count = np.count_nonzero(w)
            norm0.append(non_zero_count)

        # This code will plot your L0-norm as a function of C
        plt.plot(C_range, norm0)
        plt.xscale("log")
    plt.legend([penalties[0], penalties[1]])
    plt.xlabel("Value of C")
    plt.ylabel("Norm of theta")

    # NOTE: plot will be saved in the current directory
    plt.savefig("L0_Norm.png", dpi=200)
    plt.close()


def select_param_RBF(
    X: npt.NDArray[np.float64],
    y: npt.NDArray[np.int64],
    metric: str = "accuracy",
    k: int = 5,
    C_range: list[float] = [],
    gamma_range: list[float] = [],
) -> tuple[float, float]:
    """
    Sweeps different settings for the hyperparameter of a RBF Kernel Ridge Regression,
    calculating the k-fold CV performance for each setting on X, y.
    
    Args:
        X: (n,d) array of feature vectors, where n is the number of examples
        and d is the number of features
        y: (n,) array of binary labels {1,-1}
        k: the number of folds (default=5)
        metric: the performance metric (default='accuracy',
             other options: 'precision', 'f1_score', 'auroc', 'average_precision',
             'sensitivity', and 'specificity')
        C_range: an array with C values to be searched over
        gamma_range: an array with gamma values to be searched over
    
    Returns:
        The parameter value for a RBF Kernel Ridge Regression that maximizes the
        average k-fold CV performance.
    """
    print(f"RBF Kernel Ridge Regression Model Hyperparameter Selection based on {metric}:")
    # TODO: Implement this function acording to the docstring
    # NOTE: This function should be very similar in structure to your implementation of select_param_logreg()

    performances = []
    hyperparameters = []
    Cs = [pow(10, -2), pow(10, -1), 1, pow(10, 1), pow(10,2)]
    for C_best in Cs:
        for gamma in gamma_range:
            ridge_model = KernelRidge(alpha=1/(2*C_best), kernel='rbf', gamma=gamma)
            ridge_model.fit(X, y)

                #Does k fold cross validation using model with given hyperparameters (C_val, penalty_val)
            model_values = cv_performance(ridge_model, X, y, metric, k)

            performances.append(model_values[0])
            hyperparameters.append((C_best, gamma))


    best_index = performances.index(max(performances))

    return hyperparameters[best_index]



def Question1d(X: npt.NDArray[np.float64], features: list[str]) -> None:

    mean_values = []
    interquartile_ranges = []

    for column in X.T:
        interquartile_ranges.append(np.percentile(column, 75) - np.percentile(column, 25 ))
        mean_values.append(np.mean(column))
 
    df = pd.DataFrame({
        "features": features,
        "means": mean_values,
        "iqr": interquartile_ranges
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) \
        .relabel_index(features, axis=0)
    
    print(df)


def Question2c(X: npt.NDArray[np.float64], y: npt.NDArray[np.int64], metrics: list[str]) -> None:

    #Creating lists for C_value, penalty, and performance
    C_values = []
    penalties = []
    performances = []

    #Iterate through the metrics using selectparamlogreg storing the values in a list of tuples
    for metric_type in metrics:
        hyperparameter = select_param_logreg(X, y, metric=metric_type, k=5)
        best_C = hyperparameter[0]
        best_penalty = hyperparameter[1]
        clf = LogisticRegression(penalty = best_penalty, C = best_C, solver='liblinear', fit_intercept=False, random_state=seed)
        performance = cv_performance(clf, X, y, metric_type)

        C_values.append(best_C)
        penalties.append(best_penalty)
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


def Question2d(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    metrics: list[str]
) -> None:

    #Creating lists for median and 95% confidence interval
    medians = []
    confidence_intervals = []

    #Step 1 (Train a linear model on X_train, y_train)
    clf = LogisticRegression(penalty="l1", C=1.000, solver='liblinear', fit_intercept=False, random_state=seed)
    clf.fit(X_train, y_train)

    #Step 2 (Iterate through metrics finding their performance each time)
    for metric_type in metrics:
        result = performance(clf, X_test, y_test, metric_type, bootstrap=True)
        medians.append(result[0])
        confidence_intervals.append((result[1]))

    df = pd.DataFrame({
        "Performance Measures": metrics,
        "Median Performance": medians,
        "95% Confidence Interval": confidence_intervals
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print("C = 1.000, penalty = l1")
    print(df)



def Question2e(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
) -> None:
    
    C_range = [pow(10, -3), pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1), pow(10, 2), pow(10, 3)]
    penalties = ["l2", "l1"]

    plot_weight(X_train, y_train, C_range, penalties)
    

def Question2f(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    features: list[str]
) -> None:
    
    clf = LogisticRegression(penalty="l1", C=1.000, solver='liblinear', fit_intercept=False, random_state=seed)
    clf.fit(X_train, y_train)
    w = clf.coef_[0]

    coef_df = pd.DataFrame({
        'Feature': features,
        'Coefficient': w
    })

    most_positive = coef_df.nlargest(4, 'Coefficient')
    most_negative = coef_df.nsmallest(4, 'Coefficient')

    most_positive_features = pd.concat([most_positive])
    most_negative_features = pd.concat([most_negative])

    print(most_positive_features)
    print(most_negative_features)

'''

'''
def Question3_1b(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    metrics: list[str]
) -> None:

    #Creating lists for median and 95% confidence interval
    medians = []
    confidence_intervals = []

    #Step 1 (Train a linear model on X_train, y_train)
    clf = LogisticRegression(penalty="l2", C=1.000, class_weight={-1: 1, 1: 50}, solver='liblinear', fit_intercept=False, random_state=seed)
    clf.fit(X_train, y_train)

    #Step 2 (Iterate through metrics finding their performance each time)
    for metric_type in metrics:
        result = performance(clf, X_test, y_test, metric_type, bootstrap=True)
        medians.append(result[0])
        confidence_intervals.append((result[1]))

    df = pd.DataFrame({
        "Performance Measures": metrics,
        "Median Performance": medians,
        "95% Confidence Interval": confidence_intervals
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print("Wn = 1, Wp = 50")
    print(df)



def Question3_2a(X: npt.NDArray[np.float64], 
               y: npt.NDArray[np.int64]
) -> None:

    #Initializing the 
    #Step 1 (Creating the metric types to optimize)
    Metric_Performance_Average = []
    Wp_weights = [2, 3, 4, 5, 6]

    #Step 2 (iterating through the weights find the average of their metric performances, 
            # the best average corresponds to the best weight setting)
    for Wp_weight in Wp_weights:
        clf = LogisticRegression(penalty="l2", C=1.000, class_weight={-1: 1, 1: Wp_weight}, solver='liblinear', fit_intercept=False, random_state=seed)
        f1_score = cv_performance(clf, X, y, "f1_score")[0]
        auroc = cv_performance(clf, X, y, "auroc")[0]
        average_precision = cv_performance(clf, X, y, "average_precision")[0]
        Metric_Performance_Average.append((f1_score + auroc + average_precision)/3)
        
    #Step 3 (Finding the max metric performance for the best Wp_weight)
    best_performance = max(Metric_Performance_Average)
    best_weight = Wp_weights[Metric_Performance_Average.index(best_performance)]
    print((1, best_weight)) 

def Question3_2b(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    metrics: list[str]
) -> None:

    #Creating lists for median and 95% confidence interval
    medians = []
    confidence_intervals = []

    #Step 1 (Train a linear model on X_train, y_train)
    clf = LogisticRegression(penalty="l2", C=1.000, class_weight={-1: 1, 1: 4}, solver='liblinear', fit_intercept=False, random_state=seed)
    clf.fit(X_train, y_train)

    #Step 2 (Iterate through metrics finding their performance each time)
    for metric_type in metrics:
        result = performance(clf, X_test, y_test, metric_type, bootstrap=True)
        medians.append(result[0])
        confidence_intervals.append((result[1]))

    df = pd.DataFrame({
        "Performance Measures": metrics,
        "Median Performance": medians,
        "95% Confidence Interval": confidence_intervals
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print("Wn = 1, Wp = 4")
    print(df)


def Question3_3a(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    
) -> None:
    #set up plotting area
    plt.figure(0).clf()

    #fit logistic regression model with Wn = 1, Wp = 1 and plot ROC curve
    model_1 = LogisticRegression(penalty="l2", C=1.000, class_weight={-1: 1, 1: 1}, solver='liblinear', fit_intercept=False, random_state=seed)
    model_1.fit(X_train, y_train)
    y_pred_1 = model_1.predict_proba(X_test)[:, 1]
    fpr1, tpr1, _ = metrics.roc_curve(y_test, y_pred_1)
    auc1 = round(metrics.roc_auc_score(y_test, y_pred_1), 4)
    plt.plot(fpr1,tpr1,label="Wn = 1, Wp = 1, AUC="+str(auc1))

    #fit logistic regression model with Wn = 1, Wp = 5 and plot ROC curve
    model_2 = LogisticRegression(penalty="l2", C=1.000, class_weight={-1: 1, 1: 5}, solver='liblinear', fit_intercept=False, random_state=seed)
    model_2.fit(X_train, y_train)
    y_pred_2 = model_2.predict_proba(X_test)[:, 1]
    fpr2, tpr2, _ = metrics.roc_curve(y_test, y_pred_2)
    auc2 = round(metrics.roc_auc_score(y_test, y_pred_2), 4)
    plt.plot(fpr2,tpr2,label="Wn = 1, Wp = 5, AUC="+str(auc2))

    #add legend
    plt.legend()

    # NOTE: plot will be saved in the current directory
    plt.savefig("AUROC", dpi=200)
    plt.close()


def Question4b(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    metrics: list[str]
) -> None:

    #Creating lists for logistic regression performance and ridge regression performance
    logistic_performance = []
    ridge_performance = []

    #Step 1 (Train a linear regression model and ridge regression model)
    logistic_model = LogisticRegression(penalty="l2", C=1.000, fit_intercept=False, random_state=seed)
    logistic_model.fit(X_train, y_train)

    ridge_model = KernelRidge(alpha=1/(2*1), kernel='linear')
    ridge_model.fit(X_train, y_train)

    

    #Step 2 (Iterate through metrics finding their performance each time)
    for metric_type in metrics:
        logistic_performance.append(performance(logistic_model, X_test, y_test, metric_type, bootstrap=True))
        ridge_performance.append(performance(ridge_model, X_test, y_test, metric_type, bootstrap=True))
        
    pd.set_option("display.max_rows", None)

    df = pd.DataFrame({
        "Performance Measures": metrics,
        "L2-Regularized Log. Regression (median, 95% CI)": logistic_performance,
        "Ridge Regression (median, 95% CI)": ridge_performance
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print("C = 1.000, penalty = l2")
    print(df)

def Question4d(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64]
) -> None:

    #Creating lists for cv_performance and gamma
    gammas = [pow(10, -3), pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1), pow(10, 2)]
    performance = []

    #(Iterate through metrics finding their performance each time)
    for gamma in gammas:
        ridge_model = KernelRidge(alpha=1/(2*1.0), kernel='rbf', gamma=gamma)
        performance.append(cv_performance(ridge_model, X_train, y_train, metric="auroc", k=5))

    df = pd.DataFrame({
        "Gamma": gammas,
        "Mean, (Min, Max) CV Performance": performance
    })

    df.style \
        .format(precision=5, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print(df)


def Question4e(
    X_train: npt.NDArray[np.float64], 
    y_train: npt.NDArray[np.int64], 
    X_test: npt.NDArray[np.float64], 
    y_test: npt.NDArray[np.int64],
    metrics: list[str]   
) -> None:
    
    #Creating lists for median and 95% confidence interval
    medians = []
    confidence_intervals = []

    #Creating the lists for gamma and C
    gammas = [pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1)]
    Cs = [pow(10, -2), pow(10, -1), 1, pow(10, 1), pow(10,2)]

    c, gamma = select_param_RBF(X_train, y_train, metric="auroc", k=5, C_range = Cs, gamma_range = gammas)

    for metric in metrics:
        clf = KernelRidge(alpha=1/(2*c), kernel='rbf', gamma=gamma)
        clf.fit(X_train, y_train)
        result = performance(clf, X_test, y_test, metric)
        medians.append(result[0])
        confidence_intervals.append((result[1]))


    df = pd.DataFrame({
        "Performance Measures": metrics,
        "Median Performance": medians,
        "95% Confidence Interval": confidence_intervals
    })

    df.style \
        .format(precision=10, thousands=".", decimal=",") \
        .format_index(str.upper, axis=1) 
    
    print("C = " + str(c) + ", gamma = " + str(gamma))
    print(df)    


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
def select_best_param(
    X: npt.NDArray[np.float64],
    y: npt.NDArray[np.int64],
    metric: str = "auroc",
    k: int = 5,
    C_range: list[float] = [pow(10, -3), pow(10, -2), pow(10, -1), pow(10, 0), pow(10, 1), pow(10, 2), pow(10, 3)],
    penalties: list[str] = ["l2", "l1"],
) -> tuple[float, str, float, float]:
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
    negative_weights = [1,2,3]
    positive_weights = [1, 2, 3, 4, 5, 6, 7, 8]
    #Step 2 (Iterate over the C_range and penalties, each time creating a new logistic_regression instance)
    for C_val in C_range:
        for penalty_val in penalties:
            for Wn in negative_weights:
                for Wp in positive_weights:
                    model = LogisticRegression(penalty=penalty_val, C=C_val, class_weight={-1: Wn, 1: Wp}, solver='liblinear', fit_intercept=False, random_state=seed)

                    #Does k fold cross validation using model with given hyperparameters (C_val, penalty_val)
                    model_values = cv_performance(model, X, y, metric, k)

                    avg_perfomance.append(model_values[0])
                    hyperparameters.append((C_val, penalty_val, Wn, Wp))


    best_index = avg_perfomance.index(max(avg_perfomance))
    return hyperparameters[best_index]




def main() -> None:
    print(f"Using Seed={seed}")
    # Read data
    # NOTE: READING IN THE DATA WILL NOT WORK UNTIL YOU HAVE FINISHED
    #       IMPLEMENTING generate_feature_vector, impute_missing_values AND normalize_feature_matrix
    X_train, y_train, X_test, y_test, feature_names = get_train_test_split()
    print(X_train.shape)

    metric_list = [
        "accuracy",
        "precision",
        "f1_score",
        "auroc",
        "average_precision",
        "sensitivity",
        "specificity",
    ]

    # TODO: Questions 1, 2, 3, 4

    # Question 1

    # d)
    Question1d(X_train, feature_names)


    # Question 2

    # c)
    Question2c(X_train, y_train, metric_list)

    # d)
    Question2d(X_train, y_train, X_test, y_test, metric_list)

    # e)
    Question2e(X_train, y_train)

    # f)
    Question2f(X_train, y_train, feature_names)


    # Question 3.1

    # b)
    Question3_1b(X_train, y_train, X_test, y_test, metric_list)


    # Question 3.2

    # a) 
    Question3_2a(X_train, y_train)

    # b) 
    Question3_2b(X_train, y_train, X_test, y_test, metric_list)

    # Question 3.3

    # a)
    Question3_3a(X_train, y_train, X_test, y_test)


    # Question 4

    # b)
    Question4b(X_train, y_train, X_test, y_test, metric_list)

    # d)
    Question4d(X_train, y_train)

    # e)
    Question4e(X_train, y_train, X_test, y_test, metric_list)



    # NOTE: It is highly recomended that you create functions for each
    #       sub-question/question to organize your code!

    # Read challenge data
    # TODO: Question 5: Apply a classifier to heldout features, and then use
    #       generate_challenge_labels to print the predicted labels
    X_challenge, y_challenge, X_heldout, feature_names = get_challenge_data()

    metric_challenge = [
        "f1_score",
        "auroc"
    ]

    best_C, best_penalty, best_Wn, best_Wp = select_best_param(X_challenge, y_challenge)
    best_model = LogisticRegression(penalty = best_penalty, C = best_C, class_weight={-1: best_Wn, 1: best_Wp}, solver='liblinear', fit_intercept=False, random_state=seed)
    best_model.fit(X_challenge, y_challenge)
    y_pred = best_model.predict(X_challenge)
    y_prob = best_model.decision_function(X_challenge)
    confusion_matrix = metrics.confusion_matrix(y_train, y_pred, labels=[-1,1])
    test_y_pred = best_model.predict(X_heldout)
    test_y_prob = best_model.decision_function(X_heldout)
    test_y_pred = test_y_pred.astype(int)
    generate_challenge_labels(test_y_pred, test_y_prob, "zhujon")

    

if __name__ == "__main__":
    main()








