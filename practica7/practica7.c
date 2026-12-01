#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 256
#define MAX_AFD 1024

/*
El autómata que recibe viene en el txt de esta forma:
Línea 1: Q = estados del autómata (0, 1, 2, 3, 4)
Línea 2: Σ = alfabeto (a, b, c...)
Línea 3: estado inicial
Línea 4: estados finales (separados por coma)
Línea 5+: transiciones (estado actual, simbolo, proximo estado)
*/

int numEstados = 0, numSimbolos = 0, numFinales = 0, numTransiciones = 0;

char estados[MAX][MAX], alfabeto[MAX][MAX], finales[MAX][MAX];
char inicial[MAX], linea[MAX];

char transiciones_aux[MAX][3][MAX];
int matriz_trans[MAX][MAX][MAX]; // [origen][simbolo][destino]
int epsilon_trans[MAX][MAX];     // [origen][destino]

// Estructuras para el AFD resultante (solo estados no vacíos)
int afd_conjuntos[MAX_AFD][MAX];
int afd_trans[MAX_AFD][MAX];       // [estado_afd][simbolo_idx] -> indice_estado_afd, o -1 si es vacío (0)
int afd_es_final[MAX_AFD];         // 1 si contiene al menos un estado final del AFN
char afd_etiquetas[MAX_AFD][16];   // Nombre corto del estado AFD: A, B, C...
int num_estados_afd = 0;

void leer_txt() {
    FILE *archivo = fopen("autom2.txt", "r");

    if (archivo == NULL) {
        printf("Error al abrir autom2.txt\n");
        exit(1);
    }

    int lineaActual = 0;

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        linea[strcspn(linea, "\r\n")] = '\0';
        if (strlen(linea) == 0) {
            continue;
        }
        lineaActual++;

        if (lineaActual == 1) {
            char *token = strtok(linea, ",");
            while (token != NULL && numEstados < MAX) {
                snprintf(estados[numEstados], MAX, "%s", token);
                numEstados++;
                token = strtok(NULL, ",");
            }
        }
        else if (lineaActual == 2) {
            char *token = strtok(linea, ",");
            while (token != NULL && numSimbolos < MAX) {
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
            while (token != NULL && numFinales < MAX) {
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
            if (columna == 3 && numTransiciones < MAX) {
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
        if (strcmp(estados[estado_idx], finales[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int es_epsilon(const char *simbolo) {
    return (strcmp(simbolo, "e") == 0 || strcmp(simbolo, "eps") == 0 || strcmp(simbolo, "") == 0);
}

void crear_matriz() {
    memset(matriz_trans, 0, sizeof(matriz_trans));
    memset(epsilon_trans, 0, sizeof(epsilon_trans));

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

void epsilon_clausura(const int origen[MAX], int resultado[MAX]) {
    int pila[MAX];
    int tope = 0;

    for (int i = 0; i < numEstados; i++) {
        resultado[i] = origen[i];
        if (origen[i]) {
            pila[tope++] = i;
        }
    }

    while (tope > 0) {
        int actual = pila[--tope];
        for (int sig = 0; sig < numEstados; sig++) {
            if (epsilon_trans[actual][sig] && !resultado[sig]) {
                resultado[sig] = 1;
                pila[tope++] = sig;
            }
        }
    }
}

void mover(const int conjunto[MAX], int simbolo_idx, int destino[MAX]) {
    memset(destino, 0, sizeof(int) * MAX);

    for (int u = 0; u < numEstados; u++) {
        if (conjunto[u]) {
            for (int v = 0; v < numEstados; v++) {
                if (matriz_trans[u][simbolo_idx][v]) {
                    destino[v] = 1;
                }
            }
        }
    }
}

int conjunto_esta_vacio(const int conjunto[MAX]) {
    for (int i = 0; i < numEstados; i++) {
        if (conjunto[i]) {
            return 0;
        }
    }
    return 1;
}

int conjuntos_iguales(const int a[MAX], const int b[MAX]) {
    for (int i = 0; i < numEstados; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

int conjunto_es_final(const int conjunto[MAX]) {
    for (int i = 0; i < numEstados; i++) {
        if (conjunto[i] && es_final(i)) {
            return 1;
        }
    }
    return 0;
}

// Genera etiquetas A, B, C... y evita colisiones si un estado se llama igual
void asignar_etiqueta_afd(int idx) {
    char candidata[16];
    int n = idx;
    int pos = 0;
    char temp[16];

    do {
        temp[pos++] = (char)('A' + (n % 26));
        n = (n / 26) - 1;
    } while (n >= 0 && pos < 14);

    for (int i = 0; i < pos; i++) {
        candidata[i] = temp[pos - 1 - i];
    }
    candidata[pos] = '\0';

    if (estado(candidata) != -1) {
        snprintf(afd_etiquetas[idx], sizeof(afd_etiquetas[idx]), "%s_afd", candidata);
    } else {
        snprintf(afd_etiquetas[idx], sizeof(afd_etiquetas[idx]), "%s", candidata);
    }
}

// Retorna el índice del estado en afd_conjuntos, o -1 si el conjunto es vacío
int obtener_o_agregar_estado_afd(const int conjunto[MAX]) {
    if (conjunto_esta_vacio(conjunto)) {
        return -1;
    }

    for (int i = 0; i < num_estados_afd; i++) {
        if (conjuntos_iguales(afd_conjuntos[i], conjunto)) {
            return i;
        }
    }

    if (num_estados_afd >= MAX_AFD) {
        printf("Error: Se excedio el limite de estados del AFD (%d).\n", MAX_AFD);
        exit(1);
    }

    int idx = num_estados_afd++;
    for (int i = 0; i < numEstados; i++) {
        afd_conjuntos[idx][i] = conjunto[i];
    }
    afd_es_final[idx] = conjunto_es_final(conjunto);
    asignar_etiqueta_afd(idx);
    return idx;
}

void construir_afd(int inicial_idx) {
    num_estados_afd = 0;
    memset(afd_trans, -1, sizeof(afd_trans));

    int base_inicial[MAX] = {0};
    base_inicial[inicial_idx] = 1;

    int clausura_inicial[MAX] = {0};
    epsilon_clausura(base_inicial, clausura_inicial);

    if (obtener_o_agregar_estado_afd(clausura_inicial) == -1) {
        return;
    }

    int procesado = 0;
    while (procesado < num_estados_afd) {
        int actual_afd = procesado++;

        for (int s = 0; s < numSimbolos; s++) {
            int mov[MAX] = {0};
            int sig_clausura[MAX] = {0};

            mover(afd_conjuntos[actual_afd], s, mov);
            epsilon_clausura(mov, sig_clausura);

            // Si sig_clausura es vacío, devuelve -1 y se imprime como "0"
            afd_trans[actual_afd][s] = obtener_o_agregar_estado_afd(sig_clausura);
        }
    }
}

void formatear_conjunto_afn(int afd_idx, char *buffer, size_t tam) {
    snprintf(buffer, tam, "{");
    int primero = 1;
    for (int i = 0; i < numEstados; i++) {
        if (afd_conjuntos[afd_idx][i]) {
            if (!primero) {
                strncat(buffer, ",", tam - strlen(buffer) - 1);
            }
            strncat(buffer, estados[i], tam - strlen(buffer) - 1);
            primero = 0;
        }
    }
    strncat(buffer, "}", tam - strlen(buffer) - 1);
}

void imprimir_equivalencias_y_tabla_afd() {
    char conjunto_str[MAX];

    printf("\n=== EQUIVALENCIA DE ESTADOS DEL AFD ===\n");
    for (int i = 0; i < num_estados_afd; i++) {
        formatear_conjunto_afn(i, conjunto_str, sizeof(conjunto_str));
        printf("  %s = %s\n", afd_etiquetas[i], conjunto_str);
    }

    printf("\n=== TABLA DE TRANSICIONES DEL AFD ===\n");
    printf("Convencion: -> = Estado inicial | * = Estado final | 0 = Vacio\n\n");

    printf("%-14s", "Estado");
    for (int s = 0; s < numSimbolos; s++) {
        printf("| %-10s", alfabeto[s]);
    }
    printf("\n");

    for (int s = -1; s < numSimbolos; s++) {
        printf(s == -1 ? "--------------" : "+-----------");
    }
    printf("\n");

    for (int i = 0; i < num_estados_afd; i++) {
        char prefijo[8] = "";
        if (i == 0 && afd_es_final[i]) {
            snprintf(prefijo, sizeof(prefijo), "->* ");
        } else if (i == 0) {
            snprintf(prefijo, sizeof(prefijo), "->  ");
        } else if (afd_es_final[i]) {
            snprintf(prefijo, sizeof(prefijo), "*   ");
        } else {
            snprintf(prefijo, sizeof(prefijo), "    ");
        }

        char etiqueta_con_marca[32];
        snprintf(etiqueta_con_marca, sizeof(etiqueta_con_marca), "%s%s", prefijo, afd_etiquetas[i]);
        printf("%-14s", etiqueta_con_marca);

        for (int s = 0; s < numSimbolos; s++) {
            int dest = afd_trans[i][s];
            if (dest != -1) {
                printf("| %-10s", afd_etiquetas[dest]);
            } else {
                printf("| %-10s", "0");
            }
        }
        printf("\n");
    }

    printf("\nTotal de estados generados en el AFD: %d\n", num_estados_afd);
}

int main() {
    leer_txt();
    crear_matriz();

    int inicial_idx = estado(inicial);
    if (inicial_idx == -1) {
        printf("Error: Estado inicial '%s' no encontrado en Q.\n", inicial);
        return 1;
    }

    construir_afd(inicial_idx);
    imprimir_equivalencias_y_tabla_afd();

    return 0;
}