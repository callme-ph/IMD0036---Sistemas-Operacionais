#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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

int salvarResultado(const char* nomeArquivo, 
                   int l_a, int c_a, int** mat_a, float tempo);

int salvarResultado(const char* nomeArquivo, 
                   int l_a, int c_a, int** mat_a, float tempo) {
    
    FILE *arquivo = fopen(nomeArquivo, "w");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo para escrita");
        return 0;
    }

    fprintf(arquivo, "%d %d\n", l_a, c_a);
    for (int i = 0; i < l_a; i++) {
        for (int j = 0; j < c_a; j++) {
            fprintf(arquivo, "c%d,%d %d\n", i, j, mat_a[i][j]);
        }
    }

    /*fprintf(arquivo, "%d %d\n", l_b, c_b);
    for (int i = 0; i < l_b; i++) {
        for (int j = 0; j < c_b; j++) {
            fprintf(arquivo, "%d ", mat_b[i][j]);
        }
        fprintf(arquivo, "\n");
    }*/

    fprintf(arquivo, "%f", tempo);
    fclose(arquivo);
    return 1;
}

int lerMatriz(const char* nomeArquivo,
                int l_a, int c_a, int** mat_a);

int lerMatriz(const char* nomeArquivo,
                int l_a, int c_a, int** mat_a) {

    FILE *arquivo = fopen(nomeArquivo, "r");

    int buffer1, buffer2;

    fscanf(arquivo, "%d %d", &buffer1, &buffer2);
    
    for (int i = 0; i < l_a; i++) {
        mat_a[i] = (int*) malloc(sizeof(int) * c_a);
        for (int j = 0; j < c_a; j++) {
            fscanf(arquivo, "%d", &mat_a[i][j]);
            //printf("Valor lido em %s -- %ls -- %d \n", nomeArquivo, &mat_a[i][j], mat_a[i][j]);
        }
    }

    /*fscanf(arquivo, "%d %d", &linhas_lidas, &colunas_lidas);
    if (linhas_lidas != l_b || colunas_lidas != c_b) {
        fprintf(stderr, "Erro: Dimensoes da Matriz B no arquivo (%d x %d) nao correspondem ao esperado (%d x %d).\n",
                linhas_lidas, colunas_lidas, l_b, c_b);
        fclose(arquivo);
        return 0;
    }
    for (int i = 0; i < l_b; i++) {
        for (int j = 0; j < c_b; j++) {
            fscanf(arquivo, "%d", &mat_b[i][j]);
        }
    }*/

    fclose(arquivo);

    return 1;
}

void main(int argc, char *argv[]) {

    if ( argv == NULL ){
        perror("Nome de arquivos não foram passados. \nDigite ./Sequencial MatrizA.txt MatrizB.txt <Nome do arquivo resultante>.txt \n");
        return;
    }

    char *arquivo_MatrizA = argv[1];
    char *arquivo_MatrizB = argv[2];
    char *arquivo_MatrizC = argv[3];

    printf("Nome do primeiro arquivo lido: %s \n", arquivo_MatrizA);
    printf("Nome do segundo arquiv lido: %s \n", arquivo_MatrizB);
    printf("Nome do terceiro arquivo lido: %s \n", arquivo_MatrizC);

    /* Lendo o tamanho da matriz A para poder alocar a matriz */

    FILE *arquivoA = fopen(arquivo_MatrizA, "r");

    if (arquivoA == NULL) {
        perror("Erro ao abrir o arquivo para leitura");
        return;
    }

    int linhas_A, colunas_A;

    fscanf(arquivoA, "%d %d", &linhas_A, &colunas_A);

    int** MatrizA = (int**)malloc( sizeof(int*)* linhas_A );

    /* Lendo o tamanho da matriz B para poder alocar a matriz */

    FILE *arquivoB = fopen(arquivo_MatrizB, "r");

    if (arquivoB == NULL) {
        perror("Erro ao abrir o arquivo para leitura");
        return;
    }

    int linhas_B, colunas_B;

    fscanf(arquivoB, "%d %d", &linhas_B, &colunas_B);

    if( colunas_A != linhas_B ) {
        printf("Não é possível multiplicar duas matrízes onde a primeira tem uma quantidade de colunas diferentes da quantidade de linhas da primeira. \n");
        return;
    }
 
    int** MatrizB = (int**)malloc( sizeof(int*)* linhas_B );

    lerMatriz(arquivo_MatrizA, linhas_A, colunas_A, MatrizA);
    lerMatriz(arquivo_MatrizB, linhas_B, colunas_B, MatrizB);

    /*printf("\n MATRIZ A \n");
    for (int i = 0; i < linhas_A; i++) {
        for (int j = 0; j < colunas_A; j++) {
            printf("%d ", MatrizA[i][j]);
        }
        printf("\n");
    }

    printf("\n MATRIZ B \n");
    for (int i = 0; i < linhas_B; i++) {
        for (int j = 0; j < colunas_B; j++) {
            printf("%d ", MatrizB[i][j]);
        }
        printf("\n");
    }*/

    int** MatrizC = (int **)malloc(sizeof(int*) * linhas_A);

    for( int i = 0; i < linhas_A; i++ ){
        MatrizC[i] = (int *)malloc(sizeof(int) * colunas_B);
    }

    clock_t begin = clock();

    for( int i = 0; i < linhas_A; i++ ){
        for( int j = 0; j < colunas_B; j++ ){

            int somatorio = 0;

            for ( int k = 0; k <= colunas_A-1; k++){ somatorio = somatorio + (MatrizA[i][k] * MatrizB[k][j]); }
            
            MatrizC[i][j] = somatorio;
        }
    }
    clock_t end = clock();
    double time_spent = (double)(end - begin) / CLOCKS_PER_SEC; 

    salvarResultado(arquivo_MatrizC, linhas_A, colunas_B, MatrizC, time_spent);


    printf("\n MATRIZ C - Resultado da multiplicação. \n");
    /*for( int i = 0; i < linhas_A; i++ ){
        for( int j = 0; j < colunas_B; j++ ){
           printf("%d ", MatrizC[i][j]);
        }

        printf("\n");
    }*/
    
    printf("\nTempo para multiplicação: %f segundos. \n", time_spent);
    printf("Matriz salva em %s. \n", arquivo_MatrizC);
    

    for( int i = 0; i < linhas_A; i++ ){
        //free(matrix1[i]);
        free(MatrizC[i]);
    }
    
    /*for( int i = 0; i < l2; i++ ){
        free(matrix2[i]);
    }*/

    //free(matrix1);
    //free(matrix2);
    free(MatrizC);
    
    return;
}