import pandas as pd

df = pd.read_csv("text_data.csv")
df.to_excel("text_data.xlsx", index=False)

df_excel = pd.read_excel("text_data.xlsx")
print("Number of rows:", df_excel.shape[0])
print("Number of columns:", df_excel.shape[1])
