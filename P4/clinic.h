#ifndef CLINIC_H
#define CLINIC_H

#include <stddef.h>

/**
 * Runs the clinic simulation where the doctor can see one patient at a time,
 * and sleeps when there are no patients to see.
 * The patients arrive at random times to the clinic's parking lot,
 * and if there is room, they will enter the waiting room.
 * Otherwise, they will wait in the parking lot
 * until they see another patient leave the clinic.
 * The simulation ends once all patients are done seeing the doctor.
 *
 * @param number_of_patients The number of patients that will arrive
 *                           to the hospital.
 * @param max_occupancy The max occupancy of the clinic's  waiting room.
 * @param max_waiting_time_ms The max amount of time a patient will take
 *                            to arrive to the hospital
 *                            and how much time an appointment will take.
 */
int init_and_run_simulation(
    size_t number_of_patients,
    size_t max_occupancy,
    size_t max_waiting_time_ms
);

#endif //CLINIC_H
