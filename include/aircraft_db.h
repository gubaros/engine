#ifndef AIRCRAFT_DB_H
#define AIRCRAFT_DB_H

#include "physics.h"

int aircraft_db_load_from_config(const char *config_path);
int aircraft_db_get(const char *icao, AircraftCharacteristics *ac);
void aircraft_db_init_defaults(void);
void aircraft_db_cleanup(void);

#endif

