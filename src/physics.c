#include "../include/physics.h"
#include <math.h>
#include <string.h>

double interpolate_cl(double alpha_deg, const AircraftCharacteristics *ac) {
    if (ac->cl_alpha_count == 0) return 0.0;
    if (ac->cl_alpha_count == 1) return ac->cl_alpha_table[0][1];

    if (alpha_deg <= ac->cl_alpha_table[0][0]) {
        return ac->cl_alpha_table[0][1];
    }
    if (alpha_deg >= ac->cl_alpha_table[ac->cl_alpha_count - 1][0]) {
        return ac->cl_alpha_table[ac->cl_alpha_count - 1][1];
    }

    for (size_t i = 0; i < ac->cl_alpha_count - 1; i++) {
        double alpha0 = ac->cl_alpha_table[i][0];
        double alpha1 = ac->cl_alpha_table[i + 1][0];
        if (alpha_deg >= alpha0 && alpha_deg <= alpha1) {
            double cl0 = ac->cl_alpha_table[i][1];
            double cl1 = ac->cl_alpha_table[i + 1][1];
            double t = (alpha_deg - alpha0) / (alpha1 - alpha0);
            return cl0 + t * (cl1 - cl0);
        }
    }
    return 0.0;
}

void compute_forces(const State2D *state, const AircraftCharacteristics *ac,
                    double alpha_deg, double rho, double thrust_N,
                    double *fx, double *fz, double *lift, double *drag) {
    double v = sqrt(state->vx * state->vx + state->vz * state->vz);
    if (v < 0.1) v = 0.1;

    double cl = interpolate_cl(alpha_deg, ac);
    double cd = ac->cd0 + ac->k * cl * cl;

    double q = 0.5 * rho * v * v;
    *lift = q * ac->wing_area_m2 * cl;
    *drag = q * ac->wing_area_m2 * cd;

    double weight = ac->mass_kg * GRAVITY;

    double vx_norm = state->vx / v;
    double vz_norm = state->vz / v;

    double alpha_rad = alpha_deg * M_PI / 180.0;
    double lift_x = -(*lift) * sin(alpha_rad);
    double lift_z = (*lift) * cos(alpha_rad);
    double drag_x = -(*drag) * vx_norm;
    double drag_z = -(*drag) * vz_norm;
    double thrust_x = thrust_N * cos(alpha_rad);

    *fx = lift_x + drag_x + thrust_x;
    *fz = lift_z + drag_z - weight;
}

int simulate(const SimulationInput *input, const AircraftCharacteristics *ac,
             SimulationResult *result) {
    State2D state = input->initial_state;
    double t = 0.0;
    double dt = input->dt;
    double max_lift = 0.0;
    double min_speed = 1e9;
    int steps = 0;

    while (t < input->total_time) {
        double fx, fz, lift, drag;
        compute_forces(&state, ac, input->alpha_deg, input->rho, input->thrust_N,
                       &fx, &fz, &lift, &drag);

        if (lift > max_lift) max_lift = lift;
        double speed = sqrt(state.vx * state.vx + state.vz * state.vz);
        if (speed < min_speed) min_speed = speed;

        double ax = fx / ac->mass_kg;
        double az = fz / ac->mass_kg;

        state.vx += ax * dt;
        state.vz += az * dt;
        state.x += state.vx * dt;
        state.z += state.vz * dt;

        t += dt;
        steps++;
    }

    result->final_state = state;
    result->max_lift_N = max_lift;
    result->min_speed_mps = min_speed;
    result->time_elapsed = t;
    result->steps = steps;

    return 0;
}

