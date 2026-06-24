#include "clinic.h"

#include <assert.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "file_util.h"

pthread_mutex_t doctors_office_mutex;
pthread_cond_t doctors_office_fill_cv;
pthread_cond_t doctors_office_receive_cv;

pthread_mutex_t waiting_room_mutex;
pthread_cond_t waiting_room_fill_cv;

bool more_patients = true;

typedef struct {
    pthread_t thread;
} Patient;

typedef struct {
    pthread_t doctor;
    pthread_t patient_thread;
    bool is_busy;
} DoctorOffice;

typedef struct {
    Patient* patients;
    size_t max_capacity;
    size_t current_capacity;
} WaitingRoom;

typedef struct {
    Patient* patients;
    size_t number_of_patients;
} ParkingLot;

typedef struct {
    DoctorOffice* doctor_office;
    WaitingRoom* waiting_room;
    ParkingLot* parking_lot;
    size_t max_waiting_time_ms;
} Clinic;

/**
 * An assert that makes sure the number of patients in the waiting room
 * is under the max occupancy.
 *
 * @param waiting_room A pointer to the waiting room to check.
 */
void assert_waiting_room_occupancy(const WaitingRoom* waiting_room) {
    assert(
        waiting_room->current_capacity <= waiting_room->max_capacity &&
        waiting_room->current_capacity >= 0
    );
}

/**
 * Moves a patient from the waiting room to the doctor's office.
 *
 * @param patient_thread The patient to move.
 * @param waiting_room The clinic's waiting room.
 * @param doctor_office The clinic's doctor's office.
 */
void move_patient_to_doctors_office(
    const pthread_t patient_thread,
    WaitingRoom* waiting_room,
    DoctorOffice* doctor_office
) {
    pthread_mutex_lock(&waiting_room_mutex);

    printf("Patient %lu Leaving Waiting Room\n", patient_thread);
    bool found = false;
    for (size_t i = 1; i < waiting_room->current_capacity; i++) {
        if (waiting_room->patients[i].thread == patient_thread) {
            found = true;
        }
        if (found) {
            waiting_room->patients[i - 1] = waiting_room->patients[i];
        }
    }
    waiting_room->current_capacity--;
    assert_waiting_room_occupancy(waiting_room);

    // Add patient to doctors office
    printf("Patient %lu Entering Doctor's Office\n", patient_thread);
    doctor_office->patient_thread = patient_thread;
    doctor_office->is_busy = true;

    // Signal the doctor
    pthread_cond_signal(&doctors_office_receive_cv);

    pthread_mutex_unlock(&waiting_room_mutex);
}

/**
 * The patient thread will wait till the doctor is free,
 * and move from the waiting room to the doctor's office.
 *
 * @param patient_thread The patient thread to move.
 * @param waiting_room The clinic's waiting room.
 * @param doctor_office The clinic's only doctor's office.
 */
void wait_and_enter_doctors_office(
    const pthread_t patient_thread,
    WaitingRoom* waiting_room,
    DoctorOffice* doctor_office
) {
    pthread_mutex_lock(&doctors_office_mutex);

    // Patient waits for the doctor to check waiting room
    if (doctor_office->is_busy) {
        printf("Patient %lu Waiting in Waiting Room\n", patient_thread);
    }
    while (doctor_office->is_busy) {
        pthread_cond_wait(&doctors_office_fill_cv, &doctors_office_mutex);
    }

    move_patient_to_doctors_office(patient_thread, waiting_room, doctor_office);

    pthread_mutex_unlock(&doctors_office_mutex);
}

/**
 * The patient thread will either enter the waiting room or
 * wait to enter until a patient leaves.
 * The patient will wait if there is no room in the waiting room.
 *
 * @param patient_thread The patient trying to get into the waiting room.
 * @param waiting_room The clinic's waiting room.
 */
void wait_and_enter_waiting_room(
    const pthread_t patient_thread,
    WaitingRoom* waiting_room
) {
    // Wait for waiting room to open
    pthread_mutex_lock(&waiting_room_mutex);

    const size_t max_capacity = waiting_room->max_capacity;
    if (waiting_room->current_capacity >= max_capacity) {
        printf("Patient %lu Waiting in Parking Lot\n", patient_thread);
    }
    while (waiting_room->current_capacity >= max_capacity) {
        pthread_cond_wait(&waiting_room_fill_cv, &waiting_room_mutex);
    }

    // Add patient to the waiting room
    printf("Patient %lu Entering Waiting Room\n", patient_thread);
    waiting_room->patients[waiting_room->current_capacity++].thread =
        patient_thread;
    assert_waiting_room_occupancy(waiting_room);

    pthread_mutex_unlock(&waiting_room_mutex);
}

/**
 * Sleeps up to the given max time.
 *
 * @param max_waiting_time_ms The max sleep time in milliseconds.
 * @param patient_thread The thread that is sleeping.
 */
void sleep_a_random_amount(
    const size_t max_waiting_time_ms,
    const pthread_t patient_thread
) {
    unsigned int seed = patient_thread;
    const size_t wait_time_ms = rand_r(&seed) % max_waiting_time_ms;
    usleep(wait_time_ms * 1000);
}

/**
 * A patient's routine.
 * They will arrive to the clinic's parking lot after some random time.
 * Then they will make their way to the waiting room when it has room.
 * Then they will wait to see the doctor until the doctor is free.
 *
 * @param args A pointer to the clinic.
 * @return 0
 */
void* patient(void* args) {
    // Sleep some random amount
    const pthread_t patient_thread = pthread_self();
    const Clinic* clinic = ((Clinic*)args);
    sleep_a_random_amount(clinic->max_waiting_time_ms, patient_thread);

    // Wait to see the doctor
    printf("Patient %lu Entering Parking Lot\n", patient_thread);
    WaitingRoom* waiting_room = clinic->waiting_room;
    wait_and_enter_waiting_room(
        patient_thread,
        waiting_room
    );
    wait_and_enter_doctors_office(
        patient_thread,
        waiting_room,
        clinic->doctor_office
    );
    pthread_exit(0);
}

/**
 * Checks if the waiting room is empty.
 *
 * @param waiting_room The clinic's waiting room.
 * @return true if the waiting room is empty, else false.
 */
bool is_waiting_room_empty(const WaitingRoom* waiting_room) {
    pthread_mutex_lock(&waiting_room_mutex);

    bool waiting_room_empty = false;
    if (waiting_room->current_capacity == 0) {
        waiting_room_empty = true;
    } else {
        pthread_cond_signal(&doctors_office_fill_cv);
    }

    pthread_mutex_unlock(&waiting_room_mutex);

    return waiting_room_empty;
}

/**
 * The doctor's work routine.
 * The doctor will check the waiting room and either see a patient or nap.
 * If the waiting room is emtpy, the doctor will nap.
 *
 * @param doctor_office The clinic's doctor's office.
 * @param waiting_room The clinic's waiting room.
 * @param max_waiting_time_ms The max amount of time a patient will take
 *                            to arrive to the hospital
 *                            and how much time an appointment will take.
 */
void wait_for_and_see_patient(
    DoctorOffice* doctor_office,
    const WaitingRoom* waiting_room,
    const size_t max_waiting_time_ms
) {
    pthread_mutex_lock(&doctors_office_mutex);

    // Wait for a patient to enter
    const bool waiting_room_empty = is_waiting_room_empty(waiting_room);
    if (waiting_room_empty) {
        printf("Doctor Napping\n");
    } else {
        printf("Doctor Checking Waiting Room\n");
    }
    while (!doctor_office->is_busy) {
        pthread_cond_wait(&doctors_office_receive_cv, &doctors_office_mutex);
    }

    // Sleep some random amount to simulate appointment
    const pthread_t patient_thread = doctor_office->patient_thread;
    printf("Doctor seeing patient %lu\n", patient_thread);
    sleep_a_random_amount(max_waiting_time_ms, patient_thread);

    printf("Doctor done seeing patient %lu\n", patient_thread);
    doctor_office->is_busy = false;

    // Patient is leaving; signal parking lot
    pthread_cond_signal(&waiting_room_fill_cv);

    pthread_mutex_unlock(&doctors_office_mutex);
}

/**
 * The doctor routine.
 * Starts the work loop.
 *
 * @param args A pointer to the clinic.
 * @return
 */
void* doctor(void* args) {
    printf("Doctor Arriving\n");
    const Clinic* clinic = args;
    while (more_patients) {
        wait_for_and_see_patient(
            clinic->doctor_office,
            clinic->waiting_room,
            clinic->max_waiting_time_ms
        );
    }
    pthread_exit(0);
}

int init_and_run_simulation(
    const size_t number_of_patients,
    const size_t max_occupancy,
    const size_t max_waiting_time_ms
) {
    // Create doctor office
    DoctorOffice doctor_office = (DoctorOffice){
        .is_busy = false
    };

    // Create an empty parking lot and waiting room
    ParkingLot parking_lot = (ParkingLot){
        .number_of_patients = number_of_patients
    };
    WaitingRoom waiting_room = (WaitingRoom){
        .max_capacity = max_occupancy,
        .current_capacity = 0
    };
    parking_lot.patients = malloc(sizeof(Patient) * number_of_patients);
    if (!parking_lot.patients) {
        print_to_stderr("Failed to allocate parking lot");
        goto cleanup;
    }
    waiting_room.patients = malloc(sizeof(Patient) * max_occupancy);
    if (!waiting_room.patients) {
        print_to_stderr("Failed to allocate parking lot");
        goto cleanup;
    }

    // Create the clinic
    Clinic clinic = (Clinic){
        .doctor_office = &doctor_office,
        .waiting_room = &waiting_room,
        .parking_lot = &parking_lot,
        .max_waiting_time_ms = max_waiting_time_ms
    };

    // Init locks and CVs
    pthread_mutex_init(&waiting_room_mutex, NULL);
    pthread_mutex_init(&doctors_office_mutex, NULL);
    pthread_cond_init(&waiting_room_fill_cv, NULL);
    pthread_cond_init(&doctors_office_fill_cv, NULL);
    pthread_cond_init(&doctors_office_receive_cv, NULL);

    // Add the doctor to their office
    // Doctor is in office before any patients arrive
    pthread_create(
        &doctor_office.doctor,
        NULL,
        doctor,
        &clinic
    );

    // Add the patients to the parking lot
    for (size_t i = 0; i < number_of_patients; i++) {
        pthread_create(
            &parking_lot.patients[i].thread,
            NULL,
            patient,
            &clinic
        );
    }

    // Wait for all patients to see the doctor
    for (size_t i = 0; i < number_of_patients; i++) {
        pthread_join(parking_lot.patients[i].thread, NULL);
    }
    more_patients = false;

    free(parking_lot.patients);
    free(waiting_room.patients);
    pthread_mutex_destroy(&waiting_room_mutex);
    pthread_mutex_destroy(&doctors_office_mutex);
    pthread_cond_destroy(&waiting_room_fill_cv);
    pthread_cond_destroy(&doctors_office_fill_cv);
    pthread_cond_destroy(&doctors_office_receive_cv);
    return 0;
cleanup:
    free(parking_lot.patients);
    free(waiting_room.patients);
    pthread_mutex_destroy(&waiting_room_mutex);
    pthread_mutex_destroy(&doctors_office_mutex);
    pthread_cond_destroy(&waiting_room_fill_cv);
    pthread_cond_destroy(&doctors_office_fill_cv);
    pthread_cond_destroy(&doctors_office_receive_cv);
    return -1;
}
