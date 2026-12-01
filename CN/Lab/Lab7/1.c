#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAX 100
typedef struct {
    int addr; 
    int pref;        
    int interface;       
} Routes;

Routes table[MAX];
int cnt = 0;
int get_netmask(int pref) {
    if(pref == 0) return 0;
    return (0xFFFFFFFFU << (32 - pref));
}

int parser(const char *input, int *output) {
    int b1, b2, b3, b4;
    char extra;
    if(sscanf(input, "%u.%u.%u.%u%c", &b1, &b2, &b3, &b4, &extra) != 4) return 0; 
    if(b1 > 255 || b2 > 255 || b3 > 255 || b4 > 255) return 0;
    *output = (b1 << 24) | (b2 << 16) | (b3 << 8) | b4;
    return 1;
}

void ip2str(int ip, char *res) {
    sprintf(res, "%u.%u.%u.%u", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
}

int parse_cidr(const char *cidr_str, int *ip_out, int *preflen) {
    char ip_part[64];
    int pref;
    if(sscanf(cidr_str, "%63[^/]/%d", ip_part, &pref) != 2) return 0;
    if(pref < 0 || pref > 32) return 0;
    if(!parser(ip_part, ip_out)) return 0;
    *preflen = pref;
    *ip_out = (*ip_out) & get_netmask(pref);
    return 1;
}

int find_entry(int net_addr, int pref) {
    for(int i = 0; i < cnt; i++) {
        if(table[i].pref == pref &&
            table[i].addr == net_addr) {
            return i;
        }
    }
    return -1;
}

int add_entry(int net_addr, int pref, int interface) {
    if(find_entry(net_addr, pref) != -1) {
        printf("Error: Duplicate prefix already exists.\n");
        return 0;
    }
    table[cnt].addr = net_addr;
    table[cnt].pref = pref;
    table[cnt].interface = interface;
    cnt++;
    return 1;
}

// OP - 1
void display_table() {
    char ip_str[32];
    printf("\n--- Forwarding Table ---\n");
    printf("%-20s %-10s\n", "Network Prefix", "Interface");
    printf("-------------------------------\n");
    for (int i = 0; i < cnt; i++) {
        ip2str(table[i].addr, ip_str);
        printf("%s/%-12d %-10d\n", ip_str, table[i].pref, table[i].interface);
    }
}

// OP - 2
void lookup_destination() {
    char ip_input[64];
    int dest_ip;
    printf("Enter destination IP: ");
    if(scanf("%63s", ip_input) != 1) return;
    if(!parser(ip_input, &dest_ip)) {
        printf("Invalid IPv4 address format.\n");
        return;
    }
    int idx = -1;
    int mx = -1;
    char ip_str[32];
    printf("Matching entries:\n");
    for(int i = 0; i < cnt; i++) {
        int mask = get_netmask(table[i].pref);
        if((dest_ip & mask) == table[i].addr) {
            ip2str(table[i].addr, ip_str);
            printf("%s/%-2d Interface %d\n", ip_str, table[i].pref, table[i].interface);
            if(table[i].pref > mx) {
                mx = table[i].pref;
                idx = i;
            }
        }
    }
    if(idx != -1) {
        ip2str(table[idx].addr, ip_str);
        printf("Longest matching prefix: %s/%d\n", ip_str, table[idx].pref);
        printf("Selected output interface: %d\n", table[idx].interface);
    } 
    else printf("No matching route found.\n");
}

// Op - 3
void insert_entry() {
    char cidr_input[64];
    int interface;
    int net_addr;
    int prefix_len;

    printf("Enter network prefix in CIDR notation: ");
    if(scanf("%63s", cidr_input) != 1) return;
    if(!parse_cidr(cidr_input, &net_addr, &prefix_len)) {
        printf("Invalid CIDR prefix or length.\n");
        return;
    }
    printf("Enter output interface number: ");
    if(scanf("%d", &interface) != 1) {
        printf("Invalid interface format.\n");
        return;
    }
    if(add_entry(net_addr, prefix_len, interface)) {
        printf("Entry successfully inserted.\n");
    }
}

// Op - 4
void delete_entry() {
    char cidr_input[64];
    int net_addr;
    int prefix_len;
    printf("Enter network prefix in CIDR notation to delete: ");
    if(scanf("%63s", cidr_input) != 1) return;
    if(!parse_cidr(cidr_input, &net_addr, &prefix_len)) {
        printf("Invalid CIDR prefix or length.\n");
        return;
    }
    int idx = find_entry(net_addr, prefix_len);
    if(idx == -1) {
        printf("Entry not found in the forwarding table.\n");
        return;
    }
    for (int i = idx; i < cnt - 1; i++) {
        table[i] = table[i + 1];
    }
    cnt--;
    printf("Entry successfully deleted.\n");
}

int main() {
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

    int choice;
    while(1) {
        printf("\n1. Display forwarding table\n");
        printf("2. Lookup destination IP\n");
        printf("3. Insert forwarding entry\n");
        printf("4. Delete forwarding entry\n");
        printf("5. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        switch(choice) {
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