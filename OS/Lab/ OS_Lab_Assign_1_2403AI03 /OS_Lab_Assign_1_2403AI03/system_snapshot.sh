if [ "$#" -ne 0 ]; then
    echo "Error: This script does not accept arguments." >&2
    exit 1
fi

echo "===== SYSTEM SNAPSHOT ====="
echo "User                : $USER"
echo "Host name           : $(hostname)"
echo "Working directory   : $PWD"
echo "Login shell         : $SHELL"
echo "Date and time       : $(date '+%a %b %d %I:%M:%S %p %Z %Y')"
echo "Kernel release      : $(uname -r)"
echo "Logged-in sessions  : $(who | wc -l | tr -d ' ')"
echo ""
echo "Disk usage:"
df -h . | awk 'NR==1{print "Filesystem\tSize\tUsed\tAvail\tCapacity\tMounted on"} NR==2{print $1"\t"$2"\t"$3"\t"$4"\t"$5"\t\t"$9}'

echo ""
echo "Non-hidden directory entries:"
for item in *; do
    [ -e "$item" ] || continue
    
    if [ -f "$item" ]; then
        type="File"
    elif [ -d "$item" ]; then
        type="Directory"
    else
        type="Other"
    fi
    echo "$item : $type"
done