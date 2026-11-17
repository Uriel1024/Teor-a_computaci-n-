#include <stdio.h>
#include <string.h>

#define MAX 256

int numEstados = 0, numSimbolos = 0, numFinales = 0, numTransiciones = 0, aceptadas = 0, total_ramas = 0;

char estados[MAX][MAX], alfabeto[MAX][MAX], finales[MAX][MAX];
char inicial[MAX], linea[MAX];

char transiciones_aux[MAX][3][MAX];
int matriz_trans[MAX][MAX][MAX];    
int epsilon_trans[MAX][MAX];        

int camino_estados[MAX];
char camino_simbolos[MAX][MAX];
int profundidad_camino = 0;

void leer_txt() {
    FILE *archivo = fopen("automata.txt", "r");

    if (archivo == NULL) {
        printf("Error al abrir automata.txt\n");
        return;
    }

    int lineaActual = 0;

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        linea[strcspn(linea, "\r\n")] = '\0';
        lineaActual++;

        if (lineaActual == 1) {
            char *token = strtok(linea, ",");
            while (token != NULL) {
                snprintf(estados[numEstados], MAX, "%s", token);
                numEstados++;
                token = strtok(NULL, ",");
            }
        }
        else if (lineaActual == 2) {
            char *token = strtok(linea, ",");
            while (token != NULL) {
                snprintf(alfabeto[numSimbolos], MAX, "%s", token);
                numSimbolos++;
                token = strtok(NULL, ",");
            }
        }
        else if (lineaActual == 3) {
            snprintf(inicial, MAX, "%s", linea);
        }
        else if (lineaActual == 4) {
            char *token = strtok(linea, ",");
            while (token != NULL) {
                snprintf(finales[numFinales], MAX, "%s", token);
                numFinales++;
                token = strtok(NULL, ",");
            }
        }
        else {
            char *token = strtok(linea, ",");
            int columna = 0;
            while (token != NULL && columna < 3) {
                snprintf(transiciones_aux[numTransiciones][columna], MAX, "%s", token);
                columna++;
                token = strtok(NULL, ",");
            }
            if (columna == 3) {
                numTransiciones++;
            }
        }
    }
    fclose(archivo);
}

int estado(const char *caracter) {
    for (int i = 0; i < numEstados; i++) {
        if (strcmp(estados[i], caracter) == 0) {
            return i;
        }
    }
    return -1;
}

int obtener_simbolo(const char *simbolo) {
    for (int i = 0; i < numSimbolos; i++) {
        if (strcmp(alfabeto[i], simbolo) == 0) {
            return i;
        }
    }
    return -1;
}

int es_final(int estado_idx) {
    for (int i = 0; i < numFinales; i++) {
        if (estado(estados[estado_idx]) == estado(finales[i])) {
            return 1;
        }
    }
    return 0;
}

int es_epsilon(const char *simbolo) {
    return (strcmp(simbolo, "e") == 0 || strcmp(simbolo, "eps") == 0 || strcmp(simbolo, "") == 0);
}

void crear_matriz() {
    for (int i = 0; i < numTransiciones; i++) {
        int origen = estado(transiciones_aux[i][0]);
        char *simbolo_str = transiciones_aux[i][1];
        int destino = estado(transiciones_aux[i][2]);

        if (origen != -1 && destino != -1) {
            if (es_epsilon(simbolo_str)) {
                epsilon_trans[origen][destino] = 1;
            } else {
                int simbolo = obtener_simbolo(simbolo_str);
                if (simbolo != -1) {
                    matriz_trans[origen][simbolo][destino] = 1;
                }
            }
        }
    }
}

void imprimir_rama_actual(const char *resultado) {
    for (int i = 0; i <= profundidad_camino; i++) {
        printf("%s", estados[camino_estados[i]]);

        if (i < profundidad_camino) {
            printf(" -%s-> ", camino_simbolos[i]);
        }
    }
    printf(" [%s]\n", resultado);
}

// Función recursiva de exploración mejorada para evitar bloqueos en AFN con múltiples épsilon
void explorar(const char *cadena, int pos, int estado_idx, int contador_epsilon) {
    // Evitamos bucles infinitos de épsilon puros (si supera el número total de estados seguidos sin consumir)
    if (contador_epsilon > numEstados) {
        return;
    }

    camino_estados[profundidad_camino] = estado_idx;

    // Si ya estamos al final de la cadena, evaluamos si el estado actual es final
    if (cadena[pos] == '\0') {
        total_ramas++;
        if (es_final(estado_idx)) {
            aceptadas++;
            imprimir_rama_actual("Cadena valida");
        }
    }

    // 1. Explorar transiciones ÉPSILON
    for (int k = 0; k < numEstados; k++) {
        if (epsilon_trans[estado_idx][k]) {
            profundidad_camino++;
            snprintf(camino_simbolos[profundidad_camino - 1], MAX, "e");
            
            explorar(cadena, pos, k, contador_epsilon + 1);
            
            profundidad_camino--; // Backtracking
        }
    }

    // 2. Explorar transiciones normales con el carácter actual de la cadena
    if (cadena[pos] != '\0') {
        char simbolo_str[2] = {cadena[pos], '\0'};
        int simbolo_idx = obtener_simbolo(simbolo_str);
        
        if (simbolo_idx != -1) {
            for (int k = 0; k < numEstados; k++) {
                if (matriz_trans[estado_idx][simbolo_idx][k]) {
                    profundidad_camino++;
                    snprintf(camino_simbolos[profundidad_camino - 1], MAX, "%s", simbolo_str);
                    
                    // Al consumir un símbolo real, reiniciamos el contador de épsilon consecutivos
                    explorar(cadena, pos + 1, k, 0);
                    
                    profundidad_camino--; // Backtracking
                }
            }
        }
    }
}

int main() {
    leer_txt();
    crear_matriz();

    char cadena[100];
    printf("Ingresa la cadena a evaluar: ");
    scanf("%99s", cadena);
    
    int inicial_idx = estado(inicial);
    if (inicial_idx == -1) {
        printf("Error: Estado inicial no encontrado.\n");
        return 1;
    }

    profundidad_camino = 0;
    total_ramas = 0;
    aceptadas = 0;

    printf("\nRamas posibles:\n");
    explorar(cadena, 0, inicial_idx, 0);
    
    printf("\nTotal de ramas: %d (Aceptadas: %d)\n", total_ramas, aceptadas);

    return 0;
}