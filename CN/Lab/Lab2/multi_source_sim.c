#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// --- Input Parameters Structure ---
typedef struct {
  double L_bytes;
  double R_sr;
  double R_rd;
  double d_prop_sr;
  double d_prop_rd;
  double d_proc;
  int K;
  int N_packets;
  int num_sources;
} SimParams;

// Generate exponentially distributed random variables
double generate_exponential(double lambda) {
  if (lambda <= 0.0)
    return 999999999.0; // effectively infinite if rate is 0
  double u = (double)rand() / RAND_MAX;
  if (u == 0.0)
    u = 0.0000000001;
  return -log(u) / lambda;
}

// Core simulation function for multiple sources
void run_multisource_simulation(double *lambdas, SimParams p, FILE *csv_file) {
  double L_bits = p.L_bytes * 8.0;

  // Calculate aggregate lambda
  double lambda_agg = 0.0;
  for (int i = 0; i < p.num_sources; i++) {
    lambda_agg += lambdas[i];
  }

  // Calculate traffic intensity (rho) based on aggregate lambda
  double rho = (lambda_agg * L_bits) / p.R_rd;

  double d_trans_sr = L_bits / p.R_sr;
  double d_trans_rd = L_bits / p.R_rd;

  int generated = p.N_packets;
  int delivered = 0;
  int dropped = 0;

  double total_q_delay = 0.0;
  double total_e2e_delay = 0.0;
  int max_q_occupancy = 0;

  double last_departure_time = 0.0;

  // Track the next arrival time for EACH independent source
  double *next_arrivals = (double *)malloc(p.num_sources * sizeof(double));
  for (int i = 0; i < p.num_sources; i++) {
    next_arrivals[i] = generate_exponential(lambdas[i]);
  }

  // Circular buffer to track packet departure times from the router queue
  double *queue_deps = (double *)malloc(p.K * sizeof(double));
  int head = 0, tail = 0, count = 0;

  for (int i = 0; i < p.N_packets; i++) {
    // Find the source with the earliest next arrival packet
    int min_index = 0;
    for (int j = 1; j < p.num_sources; j++) {
      if (next_arrivals[j] < next_arrivals[min_index]) {
        min_index = j;
      }
    }

    double current_time = next_arrivals[min_index];

    // Schedule the NEXT packet for this specific source
    next_arrivals[min_index] += generate_exponential(lambdas[min_index]);

    // Calculate arrival times at the router and the queue
    double t_arr_router = current_time + d_trans_sr + p.d_prop_sr;
    double t_arr_queue = t_arr_router + p.d_proc;

    // Clear departed packets from the queue
    while (count > 0 && queue_deps[head] <= t_arr_queue) {
      head = (head + 1) % p.K;
      count--;
    }

    // FIFO Queue logic
    if (count == p.K) {
      dropped++;
    } else {
      delivered++;

      double t_start_tx =
          (count == 0) ? t_arr_queue : MAX(t_arr_queue, last_departure_time);

      // Calculate delays
      double q_delay = t_start_tx - t_arr_queue;
      double e2e_delay = d_trans_sr + p.d_prop_sr + p.d_proc + q_delay +
                         d_trans_rd + p.d_prop_rd;

      total_q_delay += q_delay;
      total_e2e_delay += e2e_delay;

      // Calculate departure and update queue
      double t_dep = t_start_tx + d_trans_rd;
      last_departure_time = t_dep;

      queue_deps[tail] = t_dep;
      tail = (tail + 1) % p.K;
      count++;

      if (count > max_q_occupancy) {
        max_q_occupancy = count;
      }
    }
  }

  free(queue_deps);
  free(next_arrivals);

  double drop_prob = (double)dropped / generated;
  double avg_q_delay = delivered > 0 ? total_q_delay / delivered : 0.0;
  double avg_e2e_delay = delivered > 0 ? total_e2e_delay / delivered : 0.0;

  fprintf(csv_file, "%.2f,%.2f,%d,%d,%d,%.6f,%.6f,%.6f,%d\n", rho, lambda_agg,
          generated, delivered, dropped, drop_prob, avg_q_delay, avg_e2e_delay,
          max_q_occupancy);
}

int main() {
  SimParams params = {.L_bytes = 1000.0,
                      .R_sr = 10000000.0,
                      .R_rd = 1000000.0,
                      .d_prop_sr = 0.001,
                      .d_prop_rd = 0.001,
                      .d_proc = 0.0001,
                      .K = 50,
                      .N_packets = 100000,
                      .num_sources = 4};

  srand(42);

  FILE *csv_file = fopen("lab2_simulation_results.csv", "w");
  if (!csv_file) {
    printf("Error creating file.\n");
    return 1;
  }

  fprintf(csv_file,
          "Traffic Intensity (rho),Aggregate Packet Generation Rate,Number of "
          "Packets Generated,Number of Packets Delivered,Number of Packets "
          "Dropped,Packet-Drop Probability,Average Queueing Delay,Average "
          "End-to-End Delay,Maximum Queue Occupancy\n");

  printf("--- Running Part 1: Four sources with equal rates ---\n");
  double rhos[] = {0.2, 0.4, 0.6, 0.8, 0.9, 1.0, 1.2};
  for (int i = 0; i < 7; i++) {
    // Calculate aggregate lambda required to achieve this rho
    double lambda_agg = (rhos[i] * params.R_rd) / (params.L_bytes * 8.0);

    // Split equally among 4 sources
    double lambdas[4] = {lambda_agg / 4.0, lambda_agg / 4.0, lambda_agg / 4.0,
                         lambda_agg / 4.0};
    run_multisource_simulation(lambdas, params, csv_file);
  }

  printf("--- Running Part 2: Four sources with distinct rates ---\n");
  double specific_rates[4][4] = {{100, 100, 100, 700},
                                 {150, 150, 250, 450},
                                 {250, 250, 250, 250},
                                 {400, 300, 200, 100}};

  for (int i = 0; i < 4; i++) {
    run_multisource_simulation(specific_rates[i], params, csv_file);
  }

  fclose(csv_file);
  printf("Simulation complete. Data saved to 'lab2_simulation_results.csv'.\n");
  return 0;
}