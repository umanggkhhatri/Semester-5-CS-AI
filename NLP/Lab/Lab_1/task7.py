import pandas as pd

df = pd.read_csv("text_data.csv")

positive_words = {"good", "great", "happy", "excellent"}
negative_words = {"bad", "sad", "poor", "worst"}

def get_sentiment(sentence):
    words = set(sentence.lower().split())
    if words & positive_words:
        return "Positive"
    elif words & negative_words:
        return "Negative"
    else:
        return "Neutral"

df["Sentiment"] = df["Sentence"].apply(get_sentiment)
print(df[["Sentence", "Sentiment"]].to_string())
