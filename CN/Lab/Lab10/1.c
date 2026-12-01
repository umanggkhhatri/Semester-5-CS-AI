// Compile: gcc 1.c -o 1 -lm
// Run: ./1

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>

void helper(int nodes, double prob, int total_slots){
    int success_slot = 0;
    int collision_slot = 0;
    int idle_slot = 0;

    for(int i= 0 ; i < total_slots; i++){
        int transmitting_nodes = 0;
        for(int j = 0; j < nodes; j++){
            double random_value = (double)rand() / RAND_MAX;
            if(random_value < prob){
                transmitting_nodes++;
            }
        }

        if(transmitting_nodes == 1){
            success_slot++;
        } 
        else if(transmitting_nodes > 1){
            collision_slot++;
        } 
        else {
            idle_slot++;
        }
    }

    double observed_eff = (double) success_slot / total_slots;
    double theoretical_eff = nodes * prob * pow((1 - prob), nodes - 1);

    printf("Nodes: %d\n", nodes);
    printf("Transmission probability: %.2f\n", prob);
    printf("Total slots: %d\n", total_slots);
    printf("Successful slots: %d\n", success_slot);
    printf("Collision slots: %d\n", collision_slot);
    printf("Idle slots: %d\n", idle_slot);
    printf("Observed efficiency: %.2f%%\n", observed_eff * 100);
    printf("Theoretical efficiency: %.2f%%\n", theoretical_eff * 100);
}

int main(){
    srand(time(NULL));

    int nodes = 10;
    double prb = 0.25;
    int total_slot = 1000;
    int choice;
    
    while(1){
        printf("\nMenu:\n");
        printf("1. Configure Network\n");
        printf("2. Run Slotted ALOHA\n");
        printf("3. Run CSMA/CD\n");
        printf("4. Display Simulation Statistics\n");
        printf("5. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch(choice){
            case 1:
                printf("Configure Network\n");
                printf("Enter number of nodes: ");
                scanf("%d", &nodes);
                printf("Enter transmission probability: ");
                scanf("%lf", &prb);
                printf("Enter total slots: ");
                scanf("%d", &total_slot);
                break;
            case 2:
                helper(nodes, prb, total_slot);
                break;
            case 3:
                // run_csma_cd(nodes, prb, total_slot);
                break;
            case 4:
                // display_statistics();
                break;
            case 5:
                exit(0);
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }
    return 0;
}