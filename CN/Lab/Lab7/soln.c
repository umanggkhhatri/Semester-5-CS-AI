#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAX_ENTRIES 100

typedef struct {
    int network_addr; 
    int prefix_len;        
    int interface;       
} RouteEntry;

RouteEntry forwarding_table[MAX_ENTRIES];
int table_size = 0;

int get_netmask(int prefix_len) {
    if (prefix_len == 0) return 0;
    return (0xFFFFFFFFU << (32 - prefix_len));
}

int parse_ip(const char *ip_str, int *ip_out) {
    unsigned int b1, b2, b3, b4;
    char extra;
    if (sscanf(ip_str, "%u.%u.%u.%u%c", &b1, &b2, &b3, &b4, &extra) != 4) {
        return 0; 
    }
    if(b1 > 255 || b2 > 255 || b3 > 255 || b4 > 255) return 0;
    *ip_out = ((int)b1 << 24) | ((int)b2 << 16) | ((int)b3 << 8) | (int)b4;
    return 1;
}

// Convert 32-bit integer to dotted-decimal string[cite: 2]
void ip_to_str(int ip, char *buffer) {
    sprintf(buffer, "%u.%u.%u.%u",
            (ip >> 24) & 0xFF,
            (ip >> 16) & 0xFF,
            (ip >> 8) & 0xFF,
            ip & 0xFF);
}

// Parse CIDR string (e.g., "192.168.10.0/24")[cite: 1]
int parse_cidr(const char *cidr_str, int *ip_out, int *prefix_len_out) {
    char ip_part[64];
    int prefix;
    
    if (sscanf(cidr_str, "%63[^/]/%d", ip_part, &prefix) != 2) {
        return 0;
    }
    if (prefix < 0 || prefix > 32) {
        return 0;
    }
    if (!parse_ip(ip_part, ip_out)) {
        return 0;
    }

    *prefix_len_out = prefix;
    // Normalize network address using prefix mask[cite: 2]
    *ip_out = (*ip_out) & get_netmask(prefix);
    return 1;
}

// Check if an entry with identical prefix and length already exists[cite: 3]
int find_entry(int net_addr, int prefix_len) {
    for (int i = 0; i < table_size; i++) {
        if (forwarding_table[i].prefix_len == prefix_len &&
            forwarding_table[i].network_addr == net_addr) {
            return i;
        }
    }
    return -1;
}

// Add route entry to table[cite: 2]
int add_entry(int net_addr, int prefix_len, int interface) {
    if (table_size >= MAX_ENTRIES) {
        printf("Error: Forwarding table full.\n");
        return 0;
    }
    if (find_entry(net_addr, prefix_len) != -1) {
        printf("Error: Duplicate prefix %u/%d already exists.\n", net_addr, prefix_len);
        return 0;
    }
    
    forwarding_table[table_size].network_addr = net_addr;
    forwarding_table[table_size].prefix_len = prefix_len;
    forwarding_table[table_size].interface = interface;
    table_size++;
    return 1;
}

// Initialize default routes required by the assignment[cite: 1]
void init_table() {
    int ip;
    int len;

    parse_cidr("192.168.0.0/16", &ip, &len);
    add_entry(ip, len, 1);

    parse_cidr("192.168.10.0/24", &ip, &len);
    add_entry(ip, len, 2);

    parse_cidr("192.168.10.128/25", &ip, &len);
    add_entry(ip, len, 3);

    parse_cidr("10.0.0.0/8", &ip, &len);
    add_entry(ip, len, 4);

    parse_cidr("0.0.0.0/0", &ip, &len);
    add_entry(ip, len, 5);
}

// Operation 1: Display forwarding table[cite: 2]
void display_table() {
    char ip_str[32];
    printf("\n--- Forwarding Table ---\n");
    printf("%-20s %-10s\n", "Network Prefix", "Interface");
    printf("-------------------------------\n");
    for (int i = 0; i < table_size; i++) {
        ip_to_str(forwarding_table[i].network_addr, ip_str);
        printf("%s/%-12d %-10d\n", ip_str, forwarding_table[i].prefix_len, forwarding_table[i].interface);
    }
}

// Operation 2: Lookup destination IP[cite: 2]
void lookup_destination() {
    char ip_input[64];
    int dest_ip;
    
    printf("Enter destination IP: ");
    if (scanf("%63s", ip_input) != 1) return;

    if (!parse_ip(ip_input, &dest_ip)) {
        printf("Invalid IPv4 address format.\n");
        return;
    }

    int best_index = -1;
    int max_len = -1;
    char ip_str[32];

    printf("Matching entries:\n");
    for (int i = 0; i < table_size; i++) {
        int mask = get_netmask(forwarding_table[i].prefix_len);
        // Matching condition: Destination IP & Subnet mask == Network Address[cite: 2]
        if ((dest_ip & mask) == forwarding_table[i].network_addr) {
            ip_to_str(forwarding_table[i].network_addr, ip_str);
            printf("%s/%-2d Interface %d\n", ip_str, forwarding_table[i].prefix_len, forwarding_table[i].interface);

            // Longest prefix match[cite: 2]
            if (forwarding_table[i].prefix_len > max_len) {
                max_len = forwarding_table[i].prefix_len;
                best_index = i;
            }
        }
    }

    if (best_index != -1) {
        ip_to_str(forwarding_table[best_index].network_addr, ip_str);
        printf("Longest matching prefix: %s/%d\n", ip_str, forwarding_table[best_index].prefix_len);
        printf("Selected output interface: %d\n", forwarding_table[best_index].interface);
    } else {
        printf("No matching route found.\n");
    }
}

// Operation 3: Insert forwarding entry[cite: 2]
void insert_entry() {
    char cidr_input[64];
    int interface;
    int net_addr;
    int prefix_len;

    printf("Enter network prefix in CIDR notation (e.g., 172.16.0.0/12): ");
    if (scanf("%63s", cidr_input) != 1) return;

    if (!parse_cidr(cidr_input, &net_addr, &prefix_len)) {
        printf("Invalid CIDR prefix or length.\n");
        return;
    }

    printf("Enter output interface number: ");
    if (scanf("%d", &interface) != 1) {
        printf("Invalid interface format.\n");
        return;
    }

    if (add_entry(net_addr, prefix_len, interface)) {
        printf("Entry successfully inserted.\n");
    }
}

// Operation 4: Delete forwarding entry[cite: 2]
void delete_entry() {
    char cidr_input[64];
    int net_addr;
    int prefix_len;

    printf("Enter network prefix in CIDR notation to delete: ");
    if (scanf("%63s", cidr_input) != 1) return;

    if (!parse_cidr(cidr_input, &net_addr, &prefix_len)) {
        printf("Invalid CIDR prefix or length.\n");
        return;
    }

    int idx = find_entry(net_addr, prefix_len);
    if (idx == -1) {
        printf("Entry not found in the forwarding table.\n");
        return;
    }

    for (int i = idx; i < table_size - 1; i++) {
        forwarding_table[i] = forwarding_table[i + 1];
    }
    table_size--;
    printf("Entry successfully deleted.\n");
}

int main() {
    init_table();
    int choice;

    while (1) {
        printf("\n1. Display forwarding table\n");
        printf("2. Lookup destination IP\n");
        printf("3. Insert forwarding entry\n");
        printf("4. Delete forwarding entry\n");
        printf("5. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Exiting.\n");
            break;
        }

        switch (choice) {
            case 1:
                display_table();
                break;
            case 2:
                lookup_destination();
                break;
            case 3:
                insert_entry();
                break;
            case 4:
                delete_entry();
                break;
            case 5:
                printf("Exiting program.\n");
                exit(0);
            default:
                printf("Invalid choice. Please enter a number between 1 and 5.\n");
        }
    }

    return 0;
}