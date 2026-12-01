cmd_help() {
    echo "Usage: ./mini_os_toolkit.sh COMMAND [ARGUMENT]"
    echo ""
    echo "Available commands:"
    echo "  system        Display system information"
    echo "  process PID   Display information about a process"
    echo "  file PATH     Display information about a file"
    echo "  help          Display this help message"
    return 0
}

cmd_system() {
    if [ "$#" -ne 0 ]; then
        echo "Error: The system command does not accept an argument." >&2
        cmd_help
        return 1
    fi
    echo "User           : $USER"
    echo "Host name      : $(hostname)"
    echo "Working dir    : $PWD"
    echo "Login shell    : $SHELL"
    echo "Kernel release : $(uname -r)"
    echo "Date and time  : $(date '+%a %b %d %I:%M:%S %p %Z %Y')"
    return 0
}

cmd_process() {
    if [ "$#" -ne 1 ] || ! [[ "$1" =~ ^[0-9]+$ ]]; then
        echo "Error: PID must be a positive integer." >&2
        return 1
    fi
    # Use macOS compatible ps flags
    if ps -p "$1" > /dev/null 2>&1; then
        ps -p "$1" -o pid=,ppid=,user=,state=,comm= | awk '{print "PID        : "$1"\nParent PID : "$2"\nOwner      : "$3"\nState      : "$4"\nCommand    : "$5}'
        return 0
    else
        echo "Error: Process with PID $1 does not exist or cannot be inspected." >&2
        return 2
    fi
}

cmd_file() {
    if [ "$#" -ne 1 ]; then
        echo "Error: The file command requires exactly one argument." >&2
        return 1
    fi
    if [ ! -e "$1" ]; then
        echo "Error: File '$1' does not exist." >&2
        return 2
    fi
    
    filename=$(basename "$1")
    size=$(stat -f "%z" "$1")
    owner=$(stat -f "%Su" "$1")
    perms=$(stat -f "%Sp" "$1")
    lines=$(wc -l < "$1" | tr -d ' ')
    
    echo "File name   : $filename"
    echo "Size        : $size bytes"
    echo "Owner       : $owner"
    echo "Permissions : $perms"
    echo "Line count  : $lines"
    return 0
}

if [ "$#" -eq 0 ]; then
    echo "Error: Missing command." >&2
    cmd_help
    exit 1
fi

command=$1
shift 

case "$command" in
    system)
        cmd_system "$@"
        exit $?
        ;;
    process)
        cmd_process "$@"
        exit $?
        ;;
    file)
        cmd_file "$@"
        exit $?
        ;;
    help)
        if [ "$#" -ne 0 ]; then
             echo "Error: The help command does not accept an argument." >&2
             cmd_help
             exit 1
        fi
        cmd_help
        exit 0
        ;;
    *)
        echo "Error: Unknown command '$command'." >&2
        cmd_help
        exit 1
        ;;
esac