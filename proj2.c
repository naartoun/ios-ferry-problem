/**
 * @file proj2.c
 *
 * @brief IOS projekt 2 - synchronizace
 * Zdrojový kód pro program na řešení úlohy převážení automobilů a nákladních vozidel přívozem
 * pomocí semaforů a sdílené paměti.
 *
 * @author Radim Kopunec, xkopunr00
 * @date 03.05.2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <unistd.h>
#include <time.h>

enum { PR0, PR1 }; // Přístavy

// Struktura pro sdílená data
typedef struct {
    int action_counter;
    int current_harbor;
    int remaining_capacity;
    int waiting_trucks[2];
    int waiting_cars[2];
    int loaded_trucks;
    int loaded_cars;
    int processed_vehicles;
} shared_data_t;

// Globální proměnné
long N;              // Počet nákladních aut
long O;              // Počet osobních aut
long K;              // Kapacita přívozu
long TA;             // Maximální doba jízdy auta do přístavu
long TP;             // Maximální doba jízdy přívozu
FILE* output;        // Soubor pro výstup
shared_data_t* data; // Ukazatel na sdílená data

// Semafory
sem_t* sem_action;   // Semafor pro synchronizaci akcí
// Semafory pro nakládání a vykládání nákladních aut
sem_t* sem_load_truck_PR0;
sem_t* sem_load_truck_PR1;
sem_t* sem_truck_loaded;
sem_t* sem_unload_truck_PR0;
sem_t* sem_unload_truck_PR1;
sem_t* sem_truck_unloaded;
// Semafory pro nakládání a vykládání osobních aut
sem_t* sem_load_car_PR0;
sem_t* sem_load_car_PR1;
sem_t* sem_car_loaded;
sem_t* sem_unload_car_PR0;
sem_t* sem_unload_car_PR1;
sem_t* sem_car_unloaded;

/**
 * @brief Zkontroluje argumenty příkazového řádku
 * a uloží hodnoty do globálních proměnných
 * 
 * @param argc Počet argumentů
 * @param argv Pole argumentů
 */
void check_args(int argc, char* argv[]) {
    if (argc != 6) {
        fprintf(stderr, "Incorrect number of arguments.\n");
        exit(1);
    }
    char* endptr;
    N = strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || N < 0 || N >= 10000) {
        fprintf(stderr, "Invalid number of trucks.\n");
        exit(1);
    }
    O = strtol(argv[2], &endptr, 10);
    if (*endptr != '\0' || O < 0 || O >= 10000) {
        fprintf(stderr, "Invalid number of cars.\n");
        exit(1);
    }
    K = strtol(argv[3], &endptr, 10);
    if (*endptr != '\0' || K < 3 || K > 100) {
        fprintf(stderr, "Invalid capacity of ferry.\n");
        exit(1);
    }
    TA = strtol(argv[4], &endptr, 10);
    if (*endptr != '\0' || TA < 0 || TA > 10000) {
        fprintf(stderr, "Invalid time of getting vehicle to harbor.\n");
        exit(1);
    }
    TP = strtol(argv[5], &endptr, 10);
    if (*endptr != '\0' || TP < 0 || TP > 1000) {
        fprintf(stderr, "Invalid time of ferry ride.\n");
        exit(1);
    }
}

/**
 * @brief Inicializuje sdílenou paměť
 * 
 */
void memory_init() {
    data = mmap(NULL, sizeof(shared_data_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (data == MAP_FAILED) {
        fprintf(stderr, "Failed to allocate memory for shared data.\n");
        exit(1);
    }
    data->action_counter      = 1;
    data->current_harbor      = PR0;
    data->remaining_capacity  = K;
    data->waiting_trucks[PR0] = 0;
    data->waiting_trucks[PR1] = 0;
    data->waiting_cars[PR0]   = 0;
    data->waiting_cars[PR1]   = 0;
    data->loaded_trucks       = 0;
    data->loaded_cars         = 0;
    data->processed_vehicles  = 0;
}

/**
 * @brief Alokuje paměť a inicializuje semafory
 * 
 */
void semaphore_init() {
    // Alokace paměti pro semafory
    sem_action           = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_load_truck_PR0   = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_load_truck_PR1   = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_truck_loaded     = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_unload_truck_PR0 = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_unload_truck_PR1 = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_truck_unloaded   = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_load_car_PR0     = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_load_car_PR1     = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_car_loaded       = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_unload_car_PR0   = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_unload_car_PR1   = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    sem_car_unloaded     = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    // Kontrola alokace paměti
    if (sem_action           == MAP_FAILED ||
        sem_load_truck_PR0   == MAP_FAILED || sem_load_car_PR0   == MAP_FAILED || 
        sem_load_truck_PR1   == MAP_FAILED || sem_load_car_PR1   == MAP_FAILED ||
        sem_truck_loaded     == MAP_FAILED || sem_car_loaded     == MAP_FAILED ||
        sem_unload_truck_PR0 == MAP_FAILED || sem_unload_car_PR0 == MAP_FAILED ||
        sem_unload_truck_PR1 == MAP_FAILED || sem_unload_car_PR1 == MAP_FAILED ||
        sem_truck_unloaded   == MAP_FAILED || sem_car_unloaded   == MAP_FAILED) {
        fprintf(stderr, "Failed to allocate memory for semaphores.\n");
        exit(1);
    }

    // Inicializace semaforů
    if (sem_init(sem_action,           1, 1) == -1 ||
        sem_init(sem_load_truck_PR0,   1, 0) == -1 ||
        sem_init(sem_load_truck_PR1,   1, 0) == -1 ||
        sem_init(sem_truck_loaded,     1, 0) == -1 ||
        sem_init(sem_unload_truck_PR0, 1, 0) == -1 ||
        sem_init(sem_unload_truck_PR1, 1, 0) == -1 ||
        sem_init(sem_truck_unloaded,   1, 0) == -1 ||
        sem_init(sem_load_car_PR0,     1, 0) == -1 ||
        sem_init(sem_load_car_PR1,     1, 0) == -1 ||
        sem_init(sem_car_loaded,       1, 0) == -1 ||
        sem_init(sem_unload_car_PR0,   1, 0) == -1 ||
        sem_init(sem_unload_car_PR1,   1, 0) == -1 ||
        sem_init(sem_car_unloaded,     1, 0) == -1) {
        fprintf(stderr, "Failed to initialize semaphores.\n");
        exit(1);
    }
}

/**
 * @brief Zničí semafory, uvolní sdílenou paměť a zavře výstupní soubor
 * 
 */
void teardown() {
    // Uzavření souboru
    fclose(output);

    // Zničení semaforů
    sem_destroy(sem_action);
    sem_destroy(sem_load_truck_PR0);
    sem_destroy(sem_load_truck_PR1);
    sem_destroy(sem_truck_loaded);
    sem_destroy(sem_unload_truck_PR0);
    sem_destroy(sem_unload_truck_PR1);
    sem_destroy(sem_truck_unloaded);
    sem_destroy(sem_load_car_PR0);
    sem_destroy(sem_load_car_PR1);
    sem_destroy(sem_car_loaded);
    sem_destroy(sem_unload_car_PR0);
    sem_destroy(sem_unload_car_PR1);
    sem_destroy(sem_car_unloaded);

    // Uvolnění semaforů a sdílené paměti
    munmap(sem_action,           sizeof(sem_t));
    munmap(sem_load_truck_PR0,   sizeof(sem_t));
    munmap(sem_load_truck_PR1,   sizeof(sem_t));
    munmap(sem_truck_loaded,     sizeof(sem_t));
    munmap(sem_unload_truck_PR0, sizeof(sem_t));
    munmap(sem_unload_truck_PR1, sizeof(sem_t));
    munmap(sem_truck_unloaded,   sizeof(sem_t));
    munmap(sem_load_car_PR0,     sizeof(sem_t));
    munmap(sem_load_car_PR1,     sizeof(sem_t));
    munmap(sem_car_loaded,       sizeof(sem_t));
    munmap(sem_unload_car_PR0,   sizeof(sem_t));
    munmap(sem_unload_car_PR1,   sizeof(sem_t));
    munmap(sem_car_unloaded,     sizeof(sem_t));
    munmap(data,         sizeof(shared_data_t));
}

/**
 * @brief Funkce pro přívoz
 * 
 */
void ferry() {
    // Spuštění přívozu
    sem_wait(sem_action);
    fprintf(output, "%d: P: started\n", data->action_counter++);
    sem_post(sem_action);

    srand(time(NULL) ^ getpid());

    // Přívoz jezdí mezi přístavy PR0 a PR1, dokud nepřeveze všechna vozidla
    while (data->processed_vehicles < N + O) {
        usleep(rand() % (TP + 1));

        // Přívoz přijíždí do přístavu
        sem_wait(sem_action);
        fprintf(output, "%d: P: arrived to %d\n", data->action_counter++, data->current_harbor);
        sem_post(sem_action);
        
        // Vylodění všech vozidel
        while (data->remaining_capacity != K) {
            if (data->loaded_trucks > 0) {
                if (data->current_harbor == PR0) {
                    sem_post(sem_unload_truck_PR0);
                } else {
                    sem_post(sem_unload_truck_PR1);
                }
                sem_wait(sem_truck_unloaded);
                data->remaining_capacity += 3;
                data->loaded_trucks--;
                data->processed_vehicles++;
            }
            if (data->loaded_cars > 0) {
                if (data->current_harbor == PR0) {
                    sem_post(sem_unload_car_PR0);
                } else {
                    sem_post(sem_unload_car_PR1);
                }
                sem_wait(sem_car_unloaded);
                data->remaining_capacity += 1;
                data->loaded_cars--;
                data->processed_vehicles++;
            }
        }

        // Nalodění čekajících vozidel
        // Povolujeme nalodění vozidel a čekáme na potvrzení o nalodění
        while (data->remaining_capacity > 0) {
            if (data->waiting_trucks[data->current_harbor] > 0 && data->remaining_capacity >= 3) {
                if (data->current_harbor == PR0) {
                    sem_post(sem_load_truck_PR0);
                } else {
                    sem_post(sem_load_truck_PR1);
                }
                sem_wait(sem_truck_loaded);
                sem_wait(sem_action);
                data->waiting_trucks[data->current_harbor]--;
                data->remaining_capacity -= 3;
                data->loaded_trucks++;
                sem_post(sem_action);
            }
            if (data->waiting_cars[data->current_harbor] > 0 && data->remaining_capacity >= 1) {
                if (data->current_harbor == PR0) {
                    sem_post(sem_load_car_PR0);
                } else {
                    sem_post(sem_load_car_PR1);
                }
                sem_wait(sem_car_loaded);
                sem_wait(sem_action);
                data->waiting_cars[data->current_harbor]--;
                data->remaining_capacity -= 1;
                data->loaded_cars++;
                sem_post(sem_action);
            }
            // Ukončíme nalodění, pokud už není co naložit nebo není dostatečná kapacita
            if (data->waiting_cars[data->current_harbor] == 0) {
                if (data->waiting_trucks[data->current_harbor] == 0 || data->remaining_capacity < 3) {
                    break;
                }
            }
        }

        // Přívoz opouští přístav
        sem_wait(sem_action);
        fprintf(output, "%d: P: leaving %d\n", data->action_counter++, data->current_harbor);
        sem_post(sem_action);
        data->current_harbor = (data->current_harbor + 1) % 2;
    }

    usleep(rand() % (TP + 1));
    
    // Přívoz končí a jede do doků
    sem_wait(sem_action);
    fprintf(output, "%d: P: finish", data->action_counter++);
    sem_post(sem_action);
} // ferry()

/**
 * @brief Funkce pro nákladní auto
 * 
 * @param idN Číslo nákladního auta
 * @param idP Číslo přístavu, ze kterého vyjíždí přívozem
 */
void truck(int idN, int idP) {
    // Zařazení podle přístavu
    sem_wait(sem_action);
    if (idP == PR0) {
        data->waiting_trucks[PR0]++;
    } else {
        data->waiting_trucks[PR1]++;
    }
    sem_post(sem_action);

    // Spuštění nákladního auta
    sem_wait(sem_action);
    fprintf(output, "%d: N %d: started\n", data->action_counter++, idN);
    sem_post(sem_action);

    usleep(rand() % (TA + 1));

    // Příjezd do přístavu
    sem_wait(sem_action);
    fprintf(output, "%d: N %d: arrived to %d\n", data->action_counter++, idN, idP);
    sem_post(sem_action);

    // Čekání na povolení pro nalodění
    if (idP == PR0) {
        sem_wait(sem_load_truck_PR0);
    } else {
        sem_wait(sem_load_truck_PR1);
    }

    // Nalodění nákladního auta
    sem_wait(sem_action);
    fprintf(output, "%d: N %d: boarding\n", data->action_counter++, idN);
    sem_post(sem_action);
    sem_post(sem_truck_loaded); // Odeslání signálu o nalodění

    // Čekání na povolení pro vylodění
    if (idP == PR0) {
        sem_wait(sem_unload_truck_PR1);
    } else {
        sem_wait(sem_unload_truck_PR0);
    }
    
    // Vylodění nákladního auta
    sem_wait(sem_action);
    fprintf(output, "%d: N %d: leaving in %d\n", data->action_counter++, idN, data->current_harbor);
    sem_post(sem_action);
    sem_post(sem_truck_unloaded); // Odeslání signálu o vylodění
} // truck()

/**
 * @brief Funkce pro osobní auto
 * 
 * @param idO Číslo osobního auta
 * @param idP Číslo přístavu, ze kterého vyjíždí přívozem
 */
void car(int idO, int idP) {
    // Zařazení podle přístavu
    sem_wait(sem_action);
    if (idP == PR0) {
        data->waiting_cars[PR0]++;
    } else {
        data->waiting_cars[PR1]++;
    }
    sem_post(sem_action);

    // Spuštění osobního auta
    sem_wait(sem_action);
    fprintf(output, "%d: O %d: started\n", data->action_counter++, idO);
    sem_post(sem_action);

    usleep(rand() % (TA + 1));

    // Příjezd do přístavu
    sem_wait(sem_action);
    fprintf(output, "%d: O %d: arrived to %d\n", data->action_counter++, idO, idP);
    sem_post(sem_action);

    // Čekání na povolení pro nalodění
    if (idP == PR0) {
        sem_wait(sem_load_car_PR0);
    } else {
        sem_wait(sem_load_car_PR1);
    }

    // Nalodění osobního auta
    sem_wait(sem_action);
    fprintf(output, "%d: O %d: boarding\n", data->action_counter++, idO);
    sem_post(sem_action);
    sem_post(sem_car_loaded); // Odeslání signálu o nalodění

    // Čekání na povolení pro vylodění
    if (idP == PR0) {
        sem_wait(sem_unload_car_PR1);
    } else {
        sem_wait(sem_unload_car_PR0);
    }

    // Vylodění osobního auta
    sem_wait(sem_action);
    fprintf(output, "%d: O %d: leaving in %d\n", data->action_counter++, idO, data->current_harbor);
    sem_post(sem_action);
    sem_post(sem_car_unloaded); // Odeslání signálu o vylodění
} // car()

/**
 * @brief Hlavní funkce
 * 
 * @param argc Počet argumentů
 * @param argv Pole argumentů
 */
int main(int argc, char* argv[])
{
    // Nastavení vedoucího procesu
    setpgid(0, 0);

    // Kontrola argumentů
    check_args(argc, argv);

    // Otevření výstupního souboru
    if ((output = fopen("proj2.out", "w")) == NULL) {
        fprintf(stderr, "Cannot open output file.\n");
        exit(1);
    }

    // Vypnutí bufferu
    setbuf(output, NULL);

    // Inicializace sdílené paměti
    memory_init();

    // Initializace semaforů
    semaphore_init();

    // Fork proces pro přívoz
    pid_t pid_ferry = fork();
    if (pid_ferry < 0) {
        fprintf(stderr, "Fork failed at ferry.\n");
        teardown();
        kill(0, SIGTERM);
        exit(1);
    }
    if (pid_ferry == 0) {
        ferry();
        exit(0);
    }

    // Fork procesy pro nákladní auta
    for (long idN = 1; idN <= N; idN++) {
        pid_t pid_truck = fork();
        if (pid_truck < 0) {
            fprintf(stderr, "Fork failed at truck %ld.\n", idN);
            teardown();
            kill(0, SIGTERM);
            exit(1);
        }
        if (pid_truck == 0) {
            srand(time(NULL) ^ getpid());
            int idP = rand() % 2;
            truck(idN, idP);
            exit(0);
        }
    }

    // Fork procesy pro osobní auta
    for (long idO = 1; idO <= O; idO++) {
        pid_t pid_car = fork();
        if (pid_car < 0) {
            fprintf(stderr, "Fork failed at car %ld.\n", idO);
            teardown();
            kill(0, SIGTERM);
            exit(1);
        }
        if (pid_car == 0) {
            srand(time(NULL) ^ getpid());
            int idP = rand() % 2;
            car(idO, idP);
            exit(0);
        }
    }

    // Čekání na dokončení všech procesů
    while (wait(NULL) > 0);

    // Vyčištění semaforů a sdílené paměti
    teardown();

    return 0;
} // main()

/*** Konec souboru proj2.c ***/