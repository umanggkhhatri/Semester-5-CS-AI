if [ "$#" -ne 1 ] || ! [[ "$1" =~ ^[0-9]+$ ]]; then
    echo "Usage: ./number_inspector.sh <non-negative whole number>" >&2
    exit 1
fi

in=$1
len=${#in}
rev=""
sum=0
dgts=0

for (( i=$len-1; i>=0; i-- )); do
    digit="${in:$i:1}"
    rev="${rev}${digit}"
    sum=$((sum + digit))
    dgts=$((dgts + 1))
done

echo "Original : $in"
echo "Reverse  : $rev"
echo "Digits   : $dgts"
echo "Digit sum: $sum"

if [ "$in" = "$rev" ]; then
    echo "Palindrome: yes"
else
    echo "Palindrome: no"
fi




