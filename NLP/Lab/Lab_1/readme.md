# Assignment 1: Basics of NLP with Python

All the assignments will be uploaded before lab in following portal
[http://10.22.1](http://10.22.1) 1 .10 7 /~sourav/nlp_autumn_lab_202 6 /.
Please visit this portal and download the assignment for the current week.
To submit assignment into submission portal, please be careful, that filename must
match as it is mentioned in the current assignment.
So if in current assignment, you are asked to store all required output in Test.txt,
then create a file “Test.txt” and put all your output, code in that file.

You will find a link for submitting assignment
[http://10.22.1](http://10.22.1) 1 .10 7 /~sourav/nlp_autumn_lab_202 6 /submission/

To submit assignment first you need to login into the submission portal.

Login: As username give your roll number (department code in small letters) and as
password don’t put anything. System will login.

You will find a change password option. Set your password and carefully store it
somewhere. Remember, don’t put any special character in password.

You can find all your uploaded files if you press “My Home” button.

## If you want to upload a file, you find an “upload” button and select file from computer

## Task 1

Open a Python shell or Jupyter Notebook. Install the following libraries if those are not
already installed and print their versions:

- nltk
- spacy
- pandas

**Deliverable:** Screenshot of the output showing library versions. **[1 Mark]**

## Task 2

Create a .csv file named text_data.csv having the following fields:


- Sentence
- Language
- Word_Count
- Contains_Hashtag
- Contains_URL

The file should have at least **10 data points**.

Write a Python script to:

- Load the CSV into a pandas DataFrame.
- Display the first 5 rows.
- Display the column names and data types.

**Deliverable:** Your code and Screenshot of its output. **[2 Marks]**

## Task 3

Create a similar dataset in Excel, e.g., text_data.xlsx, or convert the CSV into Excel.

Write a Python script to:

- Load the Excel file into a pandas DataFrame.
- Display the number of rows and columns.

**Deliverable:** Your code and Screenshot of its output. **[2 Marks]**

## Task 4

Using any DataFrame from CSV or Excel, perform the following operations:

Write a Python script for the following operations:

- Find out all sentences having Word_Count less than or equal to 5.
- Find out the number of English sentences having Contains_URL = True.
- Sort the DataFrame by Word_Count in descending order.
- Add a new column where Label = "Short" if Word_Count <= 5, Label =
    "Medium" if 6 <= Word_Count <= 10 , and Label = "Long" if Word_Count > 10.

**Deliverable:** Your code and Screenshot of its output. **[5 Marks]**

## Task 5


Using nltk, perform tokenization on the Sentence column of the DataFrame.

Write a Python script to:

- Tokenize each sentence into words.
- Display tokens for the first 3 sentences.
- Count the total number of tokens in the dataset.

**Deliverable:** Your code and Screenshot of its output. **[2 Marks]**

## Task 6

Using regular expressions, extract URLs and hashtags from the Sentence column.

Write a Python script to:

- Extract all URLs from the dataset.
- Extract all hashtags from the dataset.
- Display the unique URLs and hashtags found.

**Deliverable:** Your code and Screenshot of its output. **[2 Marks]**

## Task 7

Create a new column in the DataFrame called Sentiment based on rule-based logic:

- Positive if the sentence contains words like good, great, happy, excellent
- Negative if the sentence contains words like bad, sad, poor, worst
- Neutral otherwise

Write a Python script to:

- Add the Sentiment column.
- Display the full DataFrame with the new column.

**Deliverable:** Your code and Screenshot of its output. **[3 Marks]**

## Submission Instructions


### Put all the deliverables in a file named “ Assignment1.txt ”

In Assignment1.txt, mention like:

- Task1 Deliverable: ...
- Task2 Deliverable: ...
- Task3 Deliverable: ...
- Task4 Deliverable: ...
- Task5 Deliverable: ...
- Task6 Deliverable: ...
- Task7 Deliverable: ...

Finally, upload this file in the submission portal.


