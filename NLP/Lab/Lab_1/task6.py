import pandas as pd
import re

df = pd.read_csv("text_data.csv")

all_urls = []
all_hashtags = []

for sentence in df["Sentence"]:
    all_urls.extend(re.findall(r'https?://\S+', sentence))
    all_hashtags.extend(re.findall(r'#\w+', sentence))

print("Unique URLs found:")
print(set(all_urls))

print("\nUnique Hashtags found:")
print(set(all_hashtags))
