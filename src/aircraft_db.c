#include "../include/aircraft_db.h"
#include "../include/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_AIRCRAFT 32
static AircraftCharacteristics aircraft_db[MAX_AIRCRAFT];
static char aircraft_icaos[MAX_AIRCRAFT][8];
static int aircraft_count = 0;

static void add_aircraft(const char *icao, const AircraftCharacteristics *ac) {
    if (aircraft_count >= MAX_AIRCRAFT) return;
    strncpy(aircraft_icaos[aircraft_count], icao, 7);
    aircraft_icaos[aircraft_count][7] = '\0';
    memcpy(&aircraft_db[aircraft_count], ac, sizeof(AircraftCharacteristics));
    aircraft_count++;
}

void aircraft_db_init_defaults(void) {
    AircraftCharacteristics c152 = {0};
    c152.mass_kg = 757.0;
    c152.wing_area_m2 = 14.9;
    c152.cd0 = 0.025;
    c152.k = 0.045;
    c152.cl_alpha_table[0][0] = -4.0; c152.cl_alpha_table[0][1] = -0.3;
    c152.cl_alpha_table[1][0] = 0.0;  c152.cl_alpha_table[1][1] = 0.0;
    c152.cl_alpha_table[2][0] = 4.0;  c152.cl_alpha_table[2][1] = 0.4;
    c152.cl_alpha_table[3][0] = 8.0;  c152.cl_alpha_table[3][1] = 0.8;
    c152.cl_alpha_table[4][0] = 12.0; c152.cl_alpha_table[4][1] = 1.1;
    c152.cl_alpha_table[5][0] = 16.0; c152.cl_alpha_table[5][1] = 1.2;
    c152.cl_alpha_count = 6;
    add_aircraft("C152", &c152);

    AircraftCharacteristics b738 = {0};
    b738.mass_kg = 65000.0;
    b738.wing_area_m2 = 124.6;
    b738.cd0 = 0.02;
    b738.k = 0.04;
    b738.cl_alpha_table[0][0] = -3.0; b738.cl_alpha_table[0][1] = -0.4;
    b738.cl_alpha_table[1][0] = 0.0;  b738.cl_alpha_table[1][1] = 0.0;
    b738.cl_alpha_table[2][0] = 3.0;  b738.cl_alpha_table[2][1] = 0.4;
    b738.cl_alpha_table[3][0] = 6.0;  b738.cl_alpha_table[3][1] = 0.8;
    b738.cl_alpha_table[4][0] = 9.0;  b738.cl_alpha_table[4][1] = 1.1;
    b738.cl_alpha_table[5][0] = 12.0; b738.cl_alpha_table[5][1] = 1.3;
    b738.cl_alpha_count = 6;
    add_aircraft("B738", &b738);
}

int aircraft_db_load_from_config(const char *config_path) {
    FILE *f = fopen(config_path, "r");
    if (!f) {
        log_warn("Cannot open config file for aircraft DB, using defaults");
        return 0;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(size + 1);
    if (!buf) {
        fclose(f);
        return -1;
    }
    fread(buf, 1, size, f);
    buf[size] = '\0';
    fclose(f);

    const char *p = buf;
    while (*p) {
        if (strncmp(p, "\"aircraft\"", 10) == 0) {
            p += 10;
            while (*p && *p != '{') p++;
            if (*p == '{') {
                p++;
                while (*p && *p != '}') {
                    while (*p && *p != '"') p++;
                    if (*p == '"') {
                        p++;
                        char icao[8] = {0};
                        int i = 0;
                        while (*p && *p != '"' && i < 7) icao[i++] = *p++;
                        if (*p == '"') p++;
                        while (*p && *p != ':') p++;
                        if (*p == ':') p++;
                        while (*p && *p != '{') p++;
                        if (*p == '{') {
                            AircraftCharacteristics ac = {0};
                            const char *ac_start = p;
                            
                            p = ac_start;
                            while (*p && *p != '}') {
                                if (strncmp(p, "\"mass_kg\"", 9) == 0) {
                                    p += 9;
                                    while (*p && *p != ':') p++;
                                    if (*p == ':') {
                                        p++;
                                        ac.mass_kg = strtod(p, (char**)&p);
                                    }
                                } else if (strncmp(p, "\"wing_area_m2\"", 14) == 0) {
                                    p += 14;
                                    while (*p && *p != ':') p++;
                                    if (*p == ':') {
                                        p++;
                                        ac.wing_area_m2 = strtod(p, (char**)&p);
                                    }
                                } else if (strncmp(p, "\"cd_polar\"", 10) == 0) {
                                    p += 10;
                                    while (*p && *p != '{') p++;
                                    if (*p == '{') {
                                        p++;
                                        while (*p && *p != '}') {
                                            if (strncmp(p, "\"cd0\"", 5) == 0) {
                                                p += 5;
                                                while (*p && *p != ':') p++;
                                                if (*p == ':') {
                                                    p++;
                                                    ac.cd0 = strtod(p, (char**)&p);
                                                }
                                            } else if (strncmp(p, "\"k\"", 3) == 0) {
                                                p += 3;
                                                while (*p && *p != ':') p++;
                                                if (*p == ':') {
                                                    p++;
                                                    ac.k = strtod(p, (char**)&p);
                                                }
                                            } else p++;
                                        }
                                    }
                                } else if (strncmp(p, "\"cl_alpha_table\"", 16) == 0) {
                                    p += 16;
                                    while (*p && *p != '[') p++;
                                    if (*p == '[') {
                                        p++;
                                        int idx = 0;
                                        while (*p && *p != ']' && idx < 32) {
                                            while (*p && *p != '{') p++;
                                            if (*p == '{') {
                                                p++;
                                                double alpha = 0, cl = 0;
                                                while (*p && *p != '}') {
                                                    if (strncmp(p, "\"alpha_deg\"", 11) == 0) {
                                                        p += 11;
                                                        while (*p && *p != ':') p++;
                                                        if (*p == ':') {
                                                            p++;
                                                            alpha = strtod(p, (char**)&p);
                                                        }
                                                    } else if (strncmp(p, "\"cl\"", 4) == 0) {
                                                        p += 4;
                                                        while (*p && *p != ':') p++;
                                                        if (*p == ':') {
                                                            p++;
                                                            cl = strtod(p, (char**)&p);
                                                        }
                                                    } else p++;
                                                }
                                                ac.cl_alpha_table[idx][0] = alpha;
                                                ac.cl_alpha_table[idx][1] = cl;
                                                idx++;
                                                while (*p && *p != '}') p++;
                                                if (*p == '}') p++;
                                                while (*p && (*p == ',' || isspace(*p))) p++;
                                            } else p++;
                                        }
                                        ac.cl_alpha_count = idx;
                                    }
                                } else p++;
                            }
                            add_aircraft(icao, &ac);
                            while (*p && *p != '}') p++;
                            if (*p == '}') p++;
                        }
                    }
                    while (*p && (*p == ',' || isspace(*p))) p++;
                }
            }
            break;
        }
        p++;
    }

    free(buf);
    return 0;
}

int aircraft_db_get(const char *icao, AircraftCharacteristics *ac) {
    for (int i = 0; i < aircraft_count; i++) {
        if (strcmp(aircraft_icaos[i], icao) == 0) {
            memcpy(ac, &aircraft_db[i], sizeof(AircraftCharacteristics));
            return 0;
        }
    }
    return -1;
}

void aircraft_db_cleanup(void) {
    aircraft_count = 0;
}

