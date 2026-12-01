import pandas as pd

df = pd.read_csv("text_data.csv")

short_sentences = df[df["Word_Count"] <= 5]
print("Sentences with Word_Count <= 5:")
print(short_sentences[["Sentence", "Word_Count"]])

english_with_url = df[(df["Language"] == "English") & (df["Contains_URL"] == True)]
print("\nNumber of English sentences with Contains_URL = True:", len(english_with_url))

sorted_df = df.sort_values(by="Word_Count", ascending=False)
print("\nDataFrame sorted by Word_Count (descending):")
print(sorted_df[["Sentence", "Word_Count"]])

def label(count):
    if count <= 5:
        return "Short"
    elif count <= 10:
        return "Medium"
    else:
        return "Long"

df["Label"] = df["Word_Count"].apply(label)
print("\nDataFrame with Label column:")
print(df[["Sentence", "Word_Count", "Label"]])
