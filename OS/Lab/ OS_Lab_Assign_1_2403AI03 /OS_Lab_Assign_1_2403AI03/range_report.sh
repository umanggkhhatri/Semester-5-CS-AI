if [ "$#" -ne 2 ] || ! [[ "$1" =~ ^-?[0-9]+$ ]] || ! [[ "$2" =~ ^-?[0-9]+$ ]]; then
    echo "Usage: ./range_report.sh <l> <r>" >&2
    exit 1
fi

l=$1
r=$2
curr=$l
ans=""
cnt=0
sum=0
even=0
odd=0

if [ "$l" -le "$r" ]; then
    step=1
else
    step=-1
fi

while true; do
    if [ -n "$ans" ]; then
        ans="${ans} ${curr}"
    else
        ans="${curr}"
    fi
    
    cnt=$((cnt + 1))
    sum=$((sum + curr))
    
    if [ $((curr % 2)) -eq 0 ]; then
        even=$((even + 1))
    else
        odd=$((odd + 1))
    fi
    
    if [ "$curr" -eq "$r" ]; then
        break
    fi
    curr=$((curr + step))
done

echo "Range: $ans"
echo "cnt: $cnt"
echo "Sum: $sum"
echo "Even: $even"
echo "Odd: $odd"
