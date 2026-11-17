#include <stdio.h>
#include <string.h>

#define MAX 256

/*
El autómata que recibe viene en el txt de esta forma:
Q = estados del autómata (0, 1, 2, 3, 4)
Σ = alfabeto (a, b, c...)
E = entradas posibles
S = salidas posibles
δ = transiciones (estado actual, entrada, próximo estado)
*/

// Variables globales para guardar el autómata y los caminos
int numEstados = 0, numSimbolos = 0, numFinales = 0, numTransiciones = 0, aceptadas = 0, total_ramas = 0;

char estados[MAX][MAX], alfabeto[MAX][MAX], finales[MAX][MAX];
char inicial[MAX], linea[MAX];

// Transiciones auxiliares y matrices
char transiciones_aux[MAX][3][MAX];
int matriz_trans[MAX][MAX][MAX];    // Transiciones normales [origen][simbolo][destino]
int epsilon_trans[MAX][MAX];        // Transiciones épsilon [origen][destino]
int visitados_epsilon[MAX][MAX];    // Control para evitar bucles infinitos [pos][estado]

// Estructuras para registrar el camino completo paso a paso (incluyendo épsilon)
int camino_estados[MAX];
char camino_simbolos[MAX][MAX];
int profundidad_camino = 0;

void leer_txt() {
    FILE *archivo = fopen("prueb.txt", "r");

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

// Función para imprimir el camino incluyendo las transiciones "e"
void imprimir_rama_actual(const char *resultado) {
    for (int i = 0; i <= profundidad_camino; i++) {
        printf("%s", estados[camino_estados[i]]);

        if (i < profundidad_camino) {
            printf(" -%s-> ", camino_simbolos[i]);
        }
    }
    printf(" [%s]\n", resultado);
}

void explorar(const char *cadena, int pos, int estado_idx) {
    if (visitados_epsilon[pos][estado_idx]) {
        return;
    }
    visitados_epsilon[pos][estado_idx] = 1;
    camino_estados[profundidad_camino] = estado_idx;

    // Llegamos al final de la cadena
    if (cadena[pos] == '\0') {
        total_ramas++;
        if (es_final(estado_idx)) {
            aceptadas++;
            imprimir_rama_actual("Cadena valida");
        }
    }

    // 1. Explorar transiciones ÉPSILON (registran "e" en el camino, pos no cambia)
    for (int k = 0; k < numEstados; k++) {
        if (epsilon_trans[estado_idx][k]) {
            profundidad_camino++;
            snprintf(camino_simbolos[profundidad_camino - 1], MAX, "e");
            explorar(cadena, pos, k);
            profundidad_camino--; // Backtracking
        }
    }

    // 2. Explorar transiciones normales con el carácter actual
    if (cadena[pos] != '\0') {
        char simbolo_str[2] = {cadena[pos], '\0'};
        int simbolo_idx = obtener_simbolo(simbolo_str);
        
        if (simbolo_idx != -1) {
            for (int k = 0; k < numEstados; k++) {
                if (matriz_trans[estado_idx][simbolo_idx][k]) {
                    profundidad_camino++;
                    snprintf(camino_simbolos[profundidad_camino - 1], MAX, "%s", simbolo_str);
                    explorar(cadena, pos + 1, k);
                    profundidad_camino--; // Backtracking
                }
            }
        }
    }

    visitados_epsilon[pos][estado_idx] = 0;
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
    printf("\nRamas posibles:\n");
    explorar(cadena, 0, inicial_idx);
    
    printf("\nTotal de ramas: %d (Aceptadas: %d)\n", total_ramas, aceptadas);

    return 0;
}