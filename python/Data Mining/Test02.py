import pandas as pd
import numpy as np

# Load the Iris dataset
data_url = "http://archive.ics.uci.edu/ml/machine-learning-databases/iris/iris.data"
column_names = ['sepal_length', 'sepal_width', 'petal_length', 'petal_width', 'class']
df = pd.read_csv(data_url, names=column_names)

# Define Chi Merge function
def chi_merge(data, column, num_intervals, stop_criteria):
    # Sort the data based on the attribute values
    sorted_data = data.sort_values(by=column)
    sorted_data.reset_index(drop=True, inplace=True)
    
    # Initialize initial intervals
    intervals = np.array_split(sorted_data[column], num_intervals)
    
    # Loop to merge intervals until stop criteria is met
    while len(intervals) > stop_criteria:
        chi_values = []
        
        # Calculate chi-square value for each adjacent interval
        for i in range(len(intervals)-1):
            observed = pd.crosstab(index=intervals[i], columns=df['class']).T.values
            expected = np.outer(observed.sum(axis=0), observed.sum(axis=1)) / observed.sum().sum()
            chi_value = (((observed - expected) ** 2) / expected).sum().sum()
            chi_values.append(chi_value)
        
        # Find the adjacent intervals with the minimum chi-square value and merge them
        min_chi_index = np.argmin(chi_values)
        intervals[min_chi_index] = pd.concat([intervals[min_chi_index], intervals[min_chi_index+1]])
        intervals.pop(min_chi_index+1)
    
    # Output the final intervals
    final_intervals = [f'{min(interval)} - {max(interval)}' for interval in intervals]
    return final_intervals

# Discretize each numerical attribute separately
num_intervals = 6
stop_criteria = num_intervals - 1

# Validate the results
for column in ['sepal_length', 'sepal_width', 'petal_length', 'petal_width']:
    print(f"Attribute: {column}")
    intervals = chi_merge(df, column, num_intervals, stop_criteria)
    
    # Get the unique values of the attribute
    attribute_values = df[column].unique()
    
    # Check if each attribute value falls within one of the intervals
    for value in attribute_values:
        in_interval = False
        for interval in intervals:
            min_val, max_val = interval.split(" - ")
            if float(min_val) <= value <= float(max_val):
                in_interval = True
                break
        if in_interval:
            print(f"{value} is in an interval")
        else:
            print(f"{value} is not in any interval")
    print()