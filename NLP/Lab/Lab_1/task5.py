import pandas as pd
import nltk
nltk.download("punkt")
nltk.download("punkt_tab")
from nltk.tokenize import word_tokenize

df = pd.read_csv("text_data.csv")

df["Tokens"] = df["Sentence"].apply(word_tokenize)

print("Tokens for first 3 sentences:")
for i in range(3):
    print(f"Sentence {i+1}:", df["Tokens"].iloc[i])

total_tokens = df["Tokens"].apply(len).sum()
print("\nTotal number of tokens in the dataset:", total_tokens)
