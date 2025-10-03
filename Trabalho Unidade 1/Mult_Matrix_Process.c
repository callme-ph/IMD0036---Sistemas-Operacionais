#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>     // Para fork(), getpid(), getppid()
#include <sys/wait.h>
#include <math.h>

/*          EXECUTAR A COMPILAÇÃO COM:       */
/*  gcc Mult_Matrix_Process.c -o Process -lm */
/* ( Por causa das bibliotecas usadas ) */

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
    int P = atoi(argv[3]);  // Processos

    // Validação do valor de P para evitar problemas
    if (P <= 0) {
        fprintf(stderr, "Erro: O valor de P deve ser um inteiro positivo.\n");
        return 1;
    }

    // Variáveis para armazenar as matrizes e suas dimensões
    int linhas_A, colunas_A, linhas_B, colunas_B;
    int **matrix1 = NULL;
    int **matrix2 = NULL;

    printf(" \n \nLendo Matrizes A e B dos arquivos TXT \n");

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
    int n1 = linhas_A;
    int m2 = colunas_B;
    long total_elementos = (long)n1 * m2;

    // Calcula o número de processos usando o valor de P
    int num_processos = (int)ceil((double)total_elementos / P);

    printf("Dimensao da Matriz Resultado: %d x %d (Total de %ld elementos)\n", n1, m2, total_elementos);
    printf("Elementos por processo (P): %d\n", P);
    printf("Numero de Processos a serem criados: %d\n", num_processos);

    // Criando os processos.
    int pids[num_processos];

    // Para contar o tempo de cálculo total
    double begin_total = clock();
    //printf(" VALOR DE CLOCK INICIAL: %f ", begin_total);

    //printf("\nIniciando criacao dos processos e calculo...\n");

    // Para cada processo definido por num_processos...
    for (int k = 0; k < num_processos; k++) {
        pids[k] = fork();

        if (pids[k] < 0) {
            perror("Erro ao criar o processo filho");
            return 1;

        } else if (pids[k] == 0) { // Processo filho

            // Determinar o intervalo de elementos que este processo deve calcular
            // inicio será sempre um multiplo de P
            // fim define o intervalo de valores a ser calculados P(k+1)
            int inicio = k * P;
            int fim = inicio + P;
            
            // Condição para limitar o valor final a partir do total de elementos
            // Evita erros de acesso a posições não existentes caso fim seja maior que o total de elementos. ( Último processo )
            if (fim > total_elementos) {
                fim = total_elementos;
            }

            // Criando o arquivo para salvar o resultado
            char nome_arquivo_resultado[50];
            sprintf(nome_arquivo_resultado, "result_processos/Resultado_Parte_%d.txt", k);
            FILE *arquivo_resultado = fopen(nome_arquivo_resultado, "w");

            if (arquivo_resultado == NULL) {
                perror("Erro ao abrir arquivo de resultado parcial");
                // Liberação de memória no processo filho em caso de erro
                if (matrix1 != NULL) {
                    for (int i = 0; i < linhas_A; i++) free(matrix1[i]);
                    free(matrix1);
                }
                if (matrix2 != NULL) {
                    for (int i = 0; i < linhas_B; i++) free(matrix2[i]);
                    free(matrix2);
                }
                exit(1); // Para finalizar o processo, por isso não usa retorno.
            }

            // Salvando o tamanho da matriz resultante na primeira linha do TXT
            fprintf(arquivo_resultado, "%d %d\n", n1, m2);

            
            clock_t begin_calc = clock();

            // Calcular os elementos no intervalo [inicio, fim)
            for (int elem_idx = inicio; elem_idx < fim; elem_idx++) {
                // Mapear a variável elem_idx para a posição [i][j] na matriz resultante
                // É necessário fazer isso pois elem_idx indica a quantidade de elementos a serem calculado
                // mas não indica os índices deles

                int i = elem_idx / m2; // Linha (M3_i,j)
                int j = elem_idx % m2; // Coluna (M3_i,j)

                int somatorio = 0;
                // Loop a seguir calcula um elemento da matriz resultante
                for (int l = 0; l < colunas_A; l++) { // 'l' é o índice de somatório
                    somatorio += matrix1[i][l] * matrix2[l][j];
                }

                // Salvar o resultado no arquivo (i, j, valor)
                fprintf(arquivo_resultado, "C%d,%d %d\n", i, j, somatorio);
            }

            // Contabilizar e salvar o tempo de execução do processo
            clock_t end_calc = clock();
            double time_spent = (double)(end_calc - begin_calc) / CLOCKS_PER_SEC;

            printf(" time spent for %d: %f \n",k, time_spent);

            fprintf(arquivo_resultado, "%f", time_spent);

            fclose(arquivo_resultado);

            // Liberar memória alocada no processo filho
            if (matrix1 != NULL) {
                for (int i = 0; i < linhas_A; i++) free(matrix1[i]);
                free(matrix1);
            }
            if (matrix2 != NULL) {
                for (int i = 0; i < linhas_B; i++) free(matrix2[i]);
                free(matrix2);
            }

            //printf(" TESTE FIM PROCESSO %d ", k);
            exit(0); // Finaliza processo

            /* LEMBRAR DE RETIRAR OS PRINTS PARA NÃO AFETAR TEMPO DE EXECUÇÃO CALCULADO */

        }
    }

    // 
    for (int k = 0; k < num_processos; k++) {
        wait(0); // Pai espera os filhos acabarem ( k filhos )
        printf("Processo filho %d (PID: %d) finalizado com status: \n", k, pids[k]);
    }
    
    double end_total = clock();
    printf(" VALOR DE CLOCK FINAL: %f ", end_total);
    // Tempo de execução do pai. 
    double time_spent_total = (end_total - begin_total) / CLOCKS_PER_SEC;

    printf("\nTodos os processos filhos terminaram.\n");
    printf("Tempo total (Pai - da criacao do 1o fork ao ultimo wait): %f segundos.\n \n \n \n", time_spent_total);

    // Liberar memória alocada no processo pai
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
        perror("Erro ao abrir o arquivo para leitura");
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
        perror("Erro ao abrir o arquivo para escrita");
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