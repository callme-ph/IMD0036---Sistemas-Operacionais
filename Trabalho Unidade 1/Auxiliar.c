#include <stdio.h>
#include <stdlib.h> // Para atoi() e srand()
#include <time.h>   // Para time()

void gerarMatriz(int linhas, int colunas, int** matriz);

void imprimirMatriz(int linhas, int colunas, int** matriz);

int salvarMatrizes(const char* nomeArquivo, 
                   int l_a, int c_a, int** mat_a);

int lerMatrizes(const char* nomeArquivo,
                int l_a, int c_a, int** mat_a);


int main(int argc, char *argv[]) {
    
    // argc deve ser 5: [nome_programa] [linhas_a] [colunas_a] [linhas_b] [colunas_b]
    if (argc != 5) {
        fprintf(stderr, "Erro: Numero incorreto de argumentos.\n");
        fprintf(stderr, "Uso: %s <linhas_a> <colunas_a> <linhas_b> <colunas_b>\n", argv[0]);
        fprintf(stderr, "Exemplo: %s 3 4 5 2\n", argv[0]);
        return 1; // Retorna 1 para indicar erro
    }

    int linhas_a = atoi(argv[1]);
    int colunas_a = atoi(argv[2]);
    int linhas_b = atoi(argv[3]);
    int colunas_b = atoi(argv[4]);
    
    // Validação simples para garantir que as dimensões são positivas
    if (linhas_a <= 0 || colunas_a <= 0 || linhas_b <= 0 || colunas_b <= 0) {
        fprintf(stderr, "Erro: As dimensoes das matrizes devem ser numeros positivos.\n");
    } else if ( colunas_a != linhas_b ){ // Verifica se as dimensões das matrizes permitem a multiplicação.
        printf("Não é possível multiplicar duas matrízes onde a quantidade de colunas da primeira é diferente da quantidade de linhas da segunda. \n");
        return 1;
    }

    int** matrizA = (int**)malloc( sizeof(int*)* linhas_a );
    int** matrizB = (int**)malloc( sizeof(int*)* linhas_b );

    gerarMatriz(linhas_a, colunas_a, matrizA);
    gerarMatriz(linhas_b, colunas_b, matrizB);

    printf("--- Matrizes Originais Geradas ---\n");
    printf("Matriz A (%d x %d):\n", linhas_a, colunas_a);
    //imprimirMatriz(linhas_a, colunas_a, matrizA);
    printf("\nMatriz B (%d x %d):\n", linhas_b, colunas_b);
    //imprimirMatriz(linhas_b, colunas_b, matrizB);

    // Salva as matrizes nos arquivos
    const char* nomeMatrizA = "MatrizA.txt";
    const char* nomeMatrizB = "MatrizB.txt";

    if (salvarMatrizes(nomeMatrizA, linhas_a, colunas_a, matrizA)) {
        printf("\n>>> Matriz A salva com sucesso no arquivo '%s'\n", nomeMatrizA);
    } else {
        printf("\n>>> Erro ao salvar a matriz A.\n");
        return 1;
    }

    if (salvarMatrizes(nomeMatrizB, linhas_b, colunas_b, matrizB)) {
        printf("\n>>> Matriz B salva com sucesso no arquivo '%s'\n", nomeMatrizB);
    } else {
        printf("\n>>> Erro ao salvar a matriz B.\n");
        return 1;
    }
    

    return 0;
}

void gerarMatriz(int linhas, int colunas, int** matriz) {
    for (int i = 0; i < linhas; i++) {
        matriz[i] = (int*) malloc(sizeof(int) * colunas);
        for (int j = 0; j < colunas; j++) {
            matriz[i][j] = 1;
        }
    }
}

void imprimirMatriz(int linhas, int colunas, int** matriz) {
    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            printf("%4d ", matriz[i][j]);
        }
        printf("\n");
    }
}

int salvarMatrizes(const char* nomeArquivo, 
                   int l_a, int c_a, int** mat_a) {
    
    FILE *arquivo = fopen(nomeArquivo, "w");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo para escrita");
        return 0;
    }

    fprintf(arquivo, "%d %d\n", l_a, c_a);
    for (int i = 0; i < l_a; i++) {
        for (int j = 0; j < c_a; j++) {
            fprintf(arquivo, "%d ", mat_a[i][j]);
        }
        fprintf(arquivo, "\n");
    }

    fclose(arquivo);
    return 1;
}

int lerMatrizes(const char* nomeArquivo,
                int l_a, int c_a, int** mat_a) {

    FILE *arquivo = fopen(nomeArquivo, "r");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo para leitura");
        return 0;
    }

    int linhas_lidas, colunas_lidas;

    fscanf(arquivo, "%d %d", &linhas_lidas, &colunas_lidas);
    if (linhas_lidas != l_a || colunas_lidas != c_a) {
        fprintf(stderr, "Erro: Dimensoes da Matriz A no arquivo (%d x %d) nao correspondem ao esperado (%d x %d).\n",
                linhas_lidas, colunas_lidas, l_a, c_a);
        fclose(arquivo);
        return 0;
    }
    for (int i = 0; i < l_a; i++) {
        for (int j = 0; j < c_a; j++) {
            fscanf(arquivo, "%d", &mat_a[i][j]);
        }
    }

    fclose(arquivo);
    return 1;
}