#ifndef PHYSICS_H
#define PHYSICS_H

#include <stddef.h>

#define GRAVITY 9.80665

typedef struct {
    double x, z;
    double vx, vz;
} State2D;

typedef struct {
    double mass_kg;
    double wing_area_m2;
    double cd0;
    double k;
    double cl_alpha_table[32][2];
    size_t cl_alpha_count;
} AircraftCharacteristics;

typedef struct {
    char aircraft_icao[8];
    double rho;
    double thrust_N;
    double alpha_deg;
    double dt;
    double total_time;
    State2D initial_state;
} SimulationInput;

typedef struct {
    State2D final_state;
    double max_lift_N;
    double min_speed_mps;
    double time_elapsed;
    int steps;
} SimulationResult;

double interpolate_cl(double alpha_deg, const AircraftCharacteristics *ac);
void compute_forces(const State2D *state, const AircraftCharacteristics *ac,
                    double alpha_deg, double rho, double thrust_N,
                    double *fx, double *fz, double *lift, double *drag);
int simulate(const SimulationInput *input, const AircraftCharacteristics *ac,
             SimulationResult *result);

#endif

