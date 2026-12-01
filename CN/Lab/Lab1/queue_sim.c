#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define INF 100000

double expo(double lambda) {
	double u = ((double)rand() + 1.0) / ((double)RAND_MAX + 2.0);
	return -log(u) / lambda;
}

int main() {
	double packByt, bwsr, bwrd, psr, prd, proc;
	int tot, count, seed;
	double lamda;

	printf("Packet length: ");
	scanf("%lf", &packByt);
	printf("Source to Router bandwidth: ");
	scanf("%lf", &bwsr);
	printf("Router to Destination bandwidth: ");
	scanf("%lf", &bwrd);
	printf("Source to Router propagation delay: ");
	scanf("%lf", &psr);
	printf("Router to Destination propagation delay: ");
	scanf("%lf", &prd);
	printf("Router processing delay: ");
	scanf("%lf", &proc);
	printf("Router queue tot: ");
	scanf("%d", &tot);
	printf("Packet generation rate: ");
	scanf("%lf", &lamda);
	printf("No. of packets: ");
	scanf("%d", &count);
	printf("Random seed: ");
	scanf("%d", &seed);

	srand(seed);

	FILE *fp = fopen("results.csv", "w");
	fprintf(fp, "rho,lambda,generated,delivered,dropped,drop_probability,avg_"
				"queue_delay,avg_end_to_end_delay,max_queue_occupancy\n");

	double bits = packByt * 8.0;
	double tx1 = bits / bwsr;
	double tx2 = bits / bwrd;
	double service = proc + tx2;

	double rhos[] = {0.1, 0.2, 0.3,  0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 0.95, 1.0, 1.1, 1.2};
	for(int r = 0; r < 13; r++) {
		double rho = rhos[r];
		double lambda = rho * bwrd / bits;
		double dept[INF];
		int l = 0, r = 0;
		double arrival = 0, lastDeparture = 0;
		int delivered = 0, dropped = 0, maxOcc = 0;
		double sumQ = 0, sumE = 0;

		for(int i = 0; i < count; i++) {
			arrival += expo(lambda);
			double routerArrival = arrival + tx1 + psr;
			while(l < r && dept[l] <= routerArrival) l++;
			int occ = r - l;
			if(occ > maxOcc) maxOcc = occ;
			if(occ >= tot) {
				dropped++;
				continue;
			}
			double qDelay = 0;
			double start;
			if(routerArrival >= lastDeparture) start = routerArrival; 
			else {
				start = lastDeparture;
				qDelay = lastDeparture - routerArrival;
			}
			double depart = start + service;
			lastDeparture = depart;
			dept[r++] = depart;
			double e2e = tx1 + psr + qDelay + proc + tx2 + prd;
			sumQ += qDelay;
			sumE += e2e;
			delivered++;
		}

		fprintf(fp, "%.2f,%.6f,%d,%d,%d,%.6f,%.6f,%.6f,%d\n", rho, lambda, count,
				delivered, dropped, (double)dropped / count,
				delivered ? sumQ / delivered : 0.0,
				delivered ? sumE / delivered : 0.0, maxOcc);
	}
	fclose(fp);
	printf("\nSUCCESS !! \nresults.csv generated successfully.\n");
	return 0;
}