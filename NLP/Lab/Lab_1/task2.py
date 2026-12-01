import pandas as pd

df = pd.read_csv("text_data.csv")
print(df.head())
print("\nColumn names and data types:")
print(df.dtypes)
