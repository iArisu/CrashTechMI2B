#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

/**
 * The maximum length of a vehicle's id.
 * 6 characters + 1 for the null terminator.
 * 
 * It is arbitrary.
 */
#define VEHICLE_ID_MAX 7

/**
 * This type represents a vehicle's id (akin to a license plate).
 * 
 * It is unclear whether the VehicleId is supposed to be an int or 
 * a string.
 * 
 * In all the concrete examples, it was an int. Though, it was
 * shown as alpha-numeric on paper.
 *
 * We will admit it to be up to 6 chars (+1 for 0-terminator).
 * Also, being 7 bytes allows to pack VehiclesLinkedNode.
 */
typedef char VehicleId[VEHICLE_ID_MAX];

/**
 * Represent's a victim's location inside the vehicle.
 * 
 * 1     - driver
 * 2     - passenger
 * 10    - pedestrians
 * other - others
 */
typedef enum UserVehicleLocation_e : uint8_t {
    USER_LOCATION_DRIVER,
    USER_LOCATION_FRONT_PASSENGER,
    USER_LOCATION_PEDESTRIAN,
    USER_LOCATION_OTHER,
} UserLocation;


/**
 * Represent's a victim's location inside the vehicle.
 * 
 * 1     - driver
 * 2     - passenger
 * 3     - pedestrians
 * 
 * Others are discarded.
 */
typedef enum UserType_e : uint8_t {
    USER_TYPE_DRIVER,
    USER_TYPE_PASSENGER,
    USER_TYPE_PEDESTRIAN,
} UserType;


/**
 * Represent's a given crash's severity.
 * 
 * 1     - unharmed
 * 2     - killed
 * 3     - seriously injured
 * 4     - slightly injured
 * 
 * Others are discarded.
 */
typedef enum CrashSeverity_e : uint8_t {
    SEVERITY_UNHARMED,
    SEVERITY_KILLED,
    SEVERITY_SERIOUSLY_INJURED,
    SEVERITY_SLIGHTLY_INJURED,
} CrashSeverity;



/**
 * Represent's a victim's (user) gender.
 * 
 * 1     - male
 * 2     - female
 * other - other
 */
typedef enum UserGender_e : uint8_t {
    USER_GENDER_MALE,
    USER_GENDER_FEMALE,
    USER_GENDER_OTHER,
} UserGender;



/**
 * Represent's a victim's (user) gender.
 * 
 * -1/0       - Unknown
 * 1          - Home -- Work
 * 2          - Home -- School
 * 3          - Shopping
 * 4          - Business trip
 * 5          - Hobbies
 * 6+         - Others
 */
typedef enum TravelPurpose_e : uint8_t {
    PURPOSE_UNKNOWN,
    PURPOSE_HOME_TO_WORK,
    PURPOSE_HOME_TO_SCHOOL,
    PURPOSE_HOME_TO_SHOPPING,
    PURPOSE_BUSINESS_TRIP,
    PURPOSE_HOBBIES,
    PURPOSE_OTHERS
} TravelPurpose;



/**
 * Represents a CSV row read from the file.
 * 
 * @note
 *       The structure is ordered as is the CSV.
 *       It is no point to sort it by field size since it is always 
 *       returned by pointer and never actually stored nor malloc'ed.
 */
typedef struct CarCrashCSVRow_s {
    /** 
     * Enough to fit 1886 (fuel car invention) - 2026 (today).
     * It is also enough to fit tested ranges (2005 - 2024).
     */
    int16_t year;

    /** Id of the collision, unique (starting from 0). */
    uint32_t collision_id;
    
    /** Alpha-numeric identifier of the vehicle. */
    VehicleId vehicle_id;

    /** Victim's location inside the vehicle. */
    UserLocation location;

    /** The user's kind (i.e. driving-related category). */
    UserType user_type;

    /** The crash severity: unharmed --> killed (4 stages). */
    CrashSeverity severity;

    /** The gender of the victim. */
    UserGender gender;

    /** Enough to fit any person born and having an accident. */
    int16_t birth_year;

    /** Purpose of the trip. */
    TravelPurpose purpose;
} CarCrashCSVRow;


/**
 * Reads a CSV row from the given file and returns it by pointer.
 *
 * @param file The file to read the row from.
 * @param out The pointer to return to.
 * @param failed The pointer to the number of failed rows (can be NULL, else must be 0 initially).
 *
 * @return true if a row was read, false if no row can be read anymore.
 *
 * @warning When this function will eventually return false, it's the caller's
 * responsability to check whether the file was fully processed (via feof) or 
 * if an error happened (via ferror).
 *
 * @warning Passing NULL to either pointer will yield false, independently
 * of the actual file state (e.g. end-of-file or start-of-file).
 */
bool read_crash_row(FILE *file, CarCrashCSVRow *out, int *failed);