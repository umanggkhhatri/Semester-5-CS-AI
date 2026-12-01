# mid3.py - Task 3: Embeddings & Insights (Word2Vec + comparison of 3 models)
import nltk
import numpy as np
import pandas as pd
from nltk.corpus import movie_reviews
from nltk.tokenize import wordpunct_tokenize
from gensim.models import Word2Vec
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.model_selection import train_test_split
from sklearn.naive_bayes import MultinomialNB
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import accuracy_score, precision_score, recall_score, f1_score

# Load data
nltk.download("movie_reviews", quiet=True)
texts, labels = [], []
for cat in movie_reviews.categories():
    for fid in movie_reviews.fileids(cat):
        texts.append(movie_reviews.raw(fid))
        labels.append(1 if cat == "pos" else 0)

X_train, X_test, y_train, y_test = train_test_split(
    texts, labels, test_size=0.2, stratify=labels, random_state=42)

def metrics(name, y_true, pred):
    return {"Model": name,
            "Accuracy": accuracy_score(y_true, pred),
            "Precision": precision_score(y_true, pred),
            "Recall": recall_score(y_true, pred),
            "F1": f1_score(y_true, pred)}

results = []

# ---- TF-IDF models (from Task 2) ----
tfidf = TfidfVectorizer(tokenizer=wordpunct_tokenize, token_pattern=None,
                        lowercase=True, max_features=20000, min_df=2)
Xtr_t = tfidf.fit_transform(X_train)
Xte_t = tfidf.transform(X_test)

nb = MultinomialNB().fit(Xtr_t, y_train)
results.append(metrics("Naive Bayes (TF-IDF)", y_test, nb.predict(Xte_t)))

lr_t = LogisticRegression(max_iter=1000).fit(Xtr_t, y_train)
results.append(metrics("Logistic Regression (TF-IDF)", y_test, lr_t.predict(Xte_t)))

# ---- Word2Vec embeddings ----
tok_train = [wordpunct_tokenize(t.lower()) for t in X_train]
tok_test = [wordpunct_tokenize(t.lower()) for t in X_test]

w2v = Word2Vec(sentences=tok_train, vector_size=100, window=5,
               min_count=2, workers=4, epochs=20, seed=42)   # trained on train set only

def sent_embedding(tokens):
    """Sentence embedding = average of word embeddings (OOV words skipped)."""
    vecs = [w2v.wv[w] for w in tokens if w in w2v.wv]
    return np.mean(vecs, axis=0) if vecs else np.zeros(w2v.vector_size)

Xtr_e = np.array([sent_embedding(t) for t in tok_train])
Xte_e = np.array([sent_embedding(t) for t in tok_test])

lr_e = LogisticRegression(max_iter=1000).fit(Xtr_e, y_train)
results.append(metrics("Logistic Regression (Word2Vec)", y_test, lr_e.predict(Xte_e)))

# ---- Comparison ----
df = pd.DataFrame(results).set_index("Model").round(4)
print(df)
print("\nBest model (by F1):", df["F1"].idxmax())
print("Insight: TF-IDF keeps sparse, high-dimensional word-specific information and works well "
      "on sentiment keywords. Averaged Word2Vec gives dense 100-d vectors that capture "
      "semantic similarity but lose word order and are trained on a small corpus here, so "
      "they often match or trail TF-IDF on small datasets.")