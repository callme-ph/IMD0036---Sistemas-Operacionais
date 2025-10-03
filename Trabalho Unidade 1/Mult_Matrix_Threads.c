#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <math.h>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/shm.h>

/*          EXECUTAR A COMPILAÇÃO COM:                 */
/*  gcc Mult_Matrix_Threads.c -o Threads -pthread -lm  */
/*  ( -pthread por causa da biblioteca de threads e    */
/*           -lm por causa da função ceil )            */


struct arg_thread {
    int arg_inicio;
    int arg_fim;
    int arg_k;
};

/* ELEMENTOS GLOBAIS */
// Não usei o compartilhamento de memória para faciliar o uso dessas variáveis pois é minha primeira vez programando
// com threads e devido ao tempo resolvi implementar assim para conseguir entregar o trabalho a tempo.

// Variáveis para armazenar as matrizes e suas dimensões
int linhas_A, colunas_A, linhas_B, colunas_B, n1, m2;
int **matrix1 = NULL;
int **matrix2 = NULL;
void* thread_return;

void* multiplicar_linha_coluna(void *arguments){
    clock_t begin_calc = clock();
    struct arg_thread *args = arguments;

    // Criando o arquivo para salvar o resultado
    char nome_arquivo_resultado[50];
    sprintf(nome_arquivo_resultado, "result_threads/Resultado_Parte_%d.txt", args->arg_k);
    FILE *arquivo_resultado = fopen(nome_arquivo_resultado, "w");

    if (arquivo_resultado == NULL) {
        perror("Erro ao abrir arquivo de resultado parcial\n");
        // Liberação de memória no processo filho em caso de erro
        if (matrix1 != NULL) {
            for (int i = 0; i < linhas_A; i++) free(matrix1[i]);
            free(matrix1);
        }
        if (matrix2 != NULL) {
            for (int i = 0; i < linhas_B; i++) free(matrix2[i]);
            free(matrix2);
        }
        pthread_exit(NULL);
    }

    // Salvando o tamanho da matriz resultante na primeira linha do TXT
    fprintf(arquivo_resultado, "%d %d\n", n1, m2);

    // Calcular os elementos no intervalo [inicio, fim]
    for (int elem_idx = args->arg_inicio; elem_idx < args->arg_fim; elem_idx++) {
        // Mapear a variável elem_idx para a posição [i][j] na matriz resultante
        // É necessário fazer isso pois elem_idx indica o elemento a ser calculado
        // mas não indica o índice dele na matriz resultante

        int i = elem_idx / m2; // Linha (M3_i,j)
        int j = elem_idx % m2; // Coluna (M3_i,j)

        int somatorio = 0;
        // Loop a seguir calcula UM elemento da matriz resultante
        for (int l = 0; l < colunas_A; l++) { // 'l' é o índice de somatório
            somatorio += matrix1[i][l] * matrix2[l][j];
        }

        // Salvar o resultado no arquivo (i, j, valor)
        fprintf(arquivo_resultado, "C%d,%d %d\n", i, j, somatorio);
    }

    //printf(" time spent for %d: %f \n",k, time_spent);

    fclose(arquivo_resultado);
    double *time_spent_ptr = (double *)malloc(sizeof(double));
    clock_t end_calc = clock();
    *time_spent_ptr = (double)(end_calc - begin_calc) / CLOCKS_PER_SEC;
    //printf("%f \n", *time_spent_ptr);

    pthread_exit((void *)time_spent_ptr);
}

int lerMatrizes(const char* nomeArquivo,
                int *l_ptr, int *c_ptr, int ***mat_ptr);

int salvarMatrizes(const char* nomeArquivo,
                   int linhas, int colunas, int **matriz);

int main(int argc, char *argv[]) {
    
    // Verifica se os argumentos necessários são recebidos
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <nome_arquivo_matriz_A> <nome_arquivo_matriz_B> <P>\n", argv[0]);
        return 1;
    }

    const char *nomeMatrizA = argv[1];
    const char *nomeMatrizB = argv[2];
    int P = atoi(argv[3]);  // Qtd. de elementos por thread

    // Validação do valor de P para evitar problemas
    if (P <= 0) {
        fprintf(stderr, "Erro: O valor de P deve ser um inteiro positivo.\n");
        return 1;
    }

    printf("Lendo Matrizes A e B dos arquivos TXT \n");

    // Leitura da Matriz A
    if (!lerMatrizes(nomeMatrizA, &linhas_A, &colunas_A, &matrix1)) {
        return 1; // lerMatrizes trata erros
    }

    // Leitura da Matriz B
    if (!lerMatrizes(nomeMatrizB, &linhas_B, &colunas_B, &matrix2)) {
        return 1; // lerMatrizes trata erros
    }

    /* Fazendo a verificação se é possivel multiplicar as matrizes
    a partir de suas dimensões após instanciar e transferir os valores para as matrizes. */

    if (colunas_A != linhas_B) {
        fprintf(stderr, "Erro: Nao e possivel multiplicar as matrizes. Colunas de A (%d) != Linhas de B (%d).\n", colunas_A, linhas_B);
        
        // Liberar memória antes de sair
        if (matrix1 != NULL) {
            for (int i = 0; i < linhas_A; i++) free(matrix1[i]);
            free(matrix1);
        }
        if (matrix2 != NULL) {
            for (int i = 0; i < linhas_B; i++) free(matrix2[i]);
            free(matrix2);
        }
        return 1;
    }

    // Tamanho da matriz resultante M3 (linhas_A x colunas_B)
    n1 = linhas_A;
    m2 = colunas_B;
    long total_elementos = n1 * m2;

    // Calcula o número de processos usando o valor de P
    int num_threads = (int)ceil((double)total_elementos / P);

    printf("Dimensao da Matriz Resultado: %d x %d (Total de %ld elementos)\n", n1, m2, total_elementos);
    printf("Elementos por thread (P): %d\n", P);
    printf("Numero de threads a serem criadas: %d\n", num_threads);

    // Criando as threads.
    pthread_t threads[num_threads];
    int status;

    printf("\nIniciando criacao das threads e calculo...\n");

    

    // Para cada thread...
    for (int k = 0; k < num_threads; k++) {

        struct arg_thread *args = malloc(sizeof(struct arg_thread));

        //printf("Entrou for\n");

        // Determinar o intervalo de elementos que a thread deve calcular
        // inicio será sempre um multiplo de P
        // fim define o elemento final dos valores a serem calculados P(k+1)
        int inicio = k * P;
        int fim = inicio + P;
            
        // Condição para limitar o valor final a partir do total de elementos
        // Evita erros de acesso a posições não existentes caso fim seja maior que o total de elementos. ( Última thread )
        if (fim > total_elementos) {
            fim = total_elementos;
        }

        args->arg_inicio = inicio;
        args->arg_fim = fim;
        args->arg_k = k;
        
        //begin_calc = clock();
        //status = pthread_create(&threads[k], NULL, multiplicar_linha_coluna, (void *)args);

        if (pthread_create(&threads[k], NULL, multiplicar_linha_coluna, (void *)args) != 0 ) {
            printf("Erro ao criar thread %d.", k);
            printf("status: %d", status);
            return 1;
        }
    }

    for ( int t = 0; t < num_threads; t++ ){
        double *time_result_ptr; 
        pthread_join(threads[t], (void **)&time_result_ptr); // Espera a thread finalizar.

        double time_spent = *time_result_ptr;

        // Contabilizar e salvar o tempo de execução da thread
        printf("Tempo de calculo da thread: %f \n", time_spent);
        // Escreve o tempo de execução nos arquivos já criados
        char nome_arquivo_resultado[50];
        sprintf(nome_arquivo_resultado, "result_threads/Resultado_Parte_%d.txt", t);
        FILE *arquivo_resultado = fopen(nome_arquivo_resultado, "a");
        fprintf(arquivo_resultado, "%f", time_spent);
        fclose(arquivo_resultado);

        /* LEMBRAR DE RETIRAR OS PRINTS PARA NÃO AFETAR TEMPO DE EXECUÇÃO CALCULADO */

    }
    
    printf("\nFunção main finalizando.\n");

    // Liberar memória alocada para matrizes A e V
    if (matrix1 != NULL) {
        for (int i = 0; i < linhas_A; i++) free(matrix1[i]);
        free(matrix1);
    }
    if (matrix2 != NULL) {
        for (int i = 0; i < linhas_B; i++) free(matrix2[i]);
        free(matrix2);
    }

    return 0;
}

int lerMatrizes(const char* nomeArquivo,
                int *l_ptr, int *c_ptr, int ***mat_ptr) {

    FILE *arquivo = fopen(nomeArquivo, "r");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo para leitura\n");
        return 0;
    }

    int linhas, colunas;

    // Lendo as dimensões que ficam no topo do arquivo
    if (fscanf(arquivo, "%d %d", &linhas, &colunas) != 2) {
        fprintf(stderr, "Erro: Formato de arquivo invalido (dimensoes) em %s.\n", nomeArquivo);
        fclose(arquivo);
        return 0;
    }

    // Aloca a primeira dimensão matriz
    int **matriz = (int **)malloc(linhas * sizeof(int *));

    for (int i = 0; i < linhas; i++) {
        // Aloca a segunda dimensão da matriz
        matriz[i] = (int *)malloc(colunas * sizeof(int));

        if (matriz[i] == NULL) {
            fprintf(stderr, "Erro: Falha na alocacao de memoria para colunas da linha %d em %s.\n", i, nomeArquivo);
            // Liberação da memória já alocada antes de sair
            for (int k = 0; k < i; k++) free(matriz[k]);
            free(matriz);
            fclose(arquivo);
            return 0;
        }
    }

    // Leitura dos elementos da matriz no TXT
    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            fscanf(arquivo, "%d", &matriz[i][j]);
        }
    }

    fclose(arquivo);

    // Atribuição dos valores lidos de volta para a main ( referencia )
    *l_ptr = linhas;
    *c_ptr = colunas;
    *mat_ptr = matriz;

    return 1;
}

int salvarMatrizes(const char* nomeArquivo,
                   int linhas, int colunas, int **matriz) {

    FILE *arquivo = fopen(nomeArquivo, "w");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo para escrita\n");
        return 0;
    }

    // Salva as dimensões na primeira linha
    fprintf(arquivo, "%d %d\n", linhas, colunas);

    // Salva os elementos nas linhas subsequentes
    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            fprintf(arquivo, "%d ", matriz[i][j]);
        }
        fprintf(arquivo, "\n");
    }

    fclose(arquivo);
    return 1;
}