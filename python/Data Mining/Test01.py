import pandas as pd

# 定义ChiMerge离散化算法函数
def chi_merge_discretization(data, column, num_intervals):
    
    # 根据列column的值对数据排序
    sorted_data = data.sort_values(column)  

    # 计算样本数量
    num_samples = len(sorted_data)
    
    # 计算初始区间边界
    boundaries = [sorted_data[column].iloc[i] for i in range(0, num_samples, num_samples // num_intervals)]  
    
    # 使用卡方检验合并相邻区间
    while len(boundaries) > num_intervals + 1:

        # 初始化卡方统计量列表
        chi_squared = []
        
        # 计算每个区间的卡方值
        for i in range(len(boundaries) - 1):

            #选择两个相邻区间的数据
            interval_data = sorted_data[(sorted_data[column] >= boundaries[i]) & (sorted_data[column] <= boundaries[i+1])]  

            # 计算区间中每个分类的实际频数
            observed_values = interval_data['class'].value_counts().sort_index().values

            # 计算区间中每个分类的理论频数 
            expected_values = sorted_data['class'].value_counts().sort_index().values * len(interval_data) / num_samples

            # 计算卡方统计量
            chi_squared_value = sum((observed_values - expected_values) ** 2 / expected_values)
            chi_squared.append(chi_squared_value)

        # 找到卡方值最小的两个区间下标
        min_chi_squared_index = chi_squared.index(min(chi_squared))
        
        # 合并这两个区间    
        boundaries.pop(min_chi_squared_index + 1)
    
    # 返回离散化后的区间边界
    return boundaries

#加载鸢尾花数据集
data_url = 'http://archive.ics.uci.edu/ml/machine-learning-databases/iris/iris.data'
column_names = ['sepal length', 'sepal width', 'petal length', 'petal width', 'class']
data = pd.read_csv(data_url, header=None, names=column_names)

# 使用ChiMerge方法离散化四个数值属性
numerical_columns = ['sepal length', 'sepal width', 'petal length', 'petal width']
num_intervals = 6 

#复制原始数据
discretized_data = data.copy()

#对每个数值属性进行离散化
for column in numerical_columns:

    #获得该属性的区间边界
    boundaries = chi_merge_discretization(discretized_data, column, num_intervals)  

    #将属性值映射到新的区间
    discretized_data[column] = pd.cut(discretized_data[column], boundaries, labels=False)

#输出离散化后数据   
print(discretized_data)

#输出每个属性的区间边界
for column in numerical_columns:

    #获得区间边界
    boundaries = chi_merge_discretization(discretized_data, column, num_intervals)

    #输出边界
    print(f"Interval boundaries for {column}: {boundaries}")