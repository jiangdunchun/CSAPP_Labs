/* 
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */ 
#include <stdio.h>
#include "cachelab.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
void trans(int M, int N, int A[N][M], int B[M][N]);
void transpose_32x32(int M, int N, int A[N][M], int B[M][N]) {
    const int block_size = 8;
    int i, j, tmp[block_size];
    for (i = 0; i < N; i += block_size) {
        for (j = 0; j < M; j += block_size) {
            int d_i, d_j;
            for (d_i = 0; d_i < block_size; d_i++) {
                for (d_j = 0; d_j < block_size; d_j++) {
                    tmp[d_j] = A[i+d_i][j+d_j];
                }
                for (d_j = 0; d_j < block_size; d_j++) {
                    B[j+d_j][i+d_i] = tmp[d_j];
                }
            }
        }
    } 
}
void transpose_64x64(int M, int N, int A[N][M], int B[M][N]) {
    const int block_size = 4;
    int i, j, tmp[block_size];
    for (i = 0; i < N; i += block_size) {
        for (j = 0; j < M; j += block_size) {
            int d_i, d_j;
            for (d_i = 0; d_i < block_size; d_i++) {
                for (d_j = 0; d_j < block_size; d_j++) {
                    tmp[d_j] = A[i+d_i][j+d_j];
                }
                for (d_j = 0; d_j < block_size; d_j++) {
                    B[j+d_j][i+d_i] = tmp[d_j];
                }
            }
        }
    } 
}
void transpose_64x64_1(int M, int N, int A[N][M], int B[M][N]) {
    int i, j, tmp[8];
    for (i = 0; i < N; i += 8) {
        for (j = 0; j < M; j += 8) {
            int k;
            for (k = 0; k < 4; k++) {
                tmp[0] = A[i+k][j+0];
                tmp[1] = A[i+k][j+1];
                tmp[2] = A[i+k][j+2];
                tmp[3] = A[i+k][j+3];
                tmp[4] = A[i+k][j+4];
                tmp[5] = A[i+k][j+5];
                tmp[6] = A[i+k][j+6];
                tmp[7] = A[i+k][j+7];

                B[j+0][i+k] = tmp[0];
                B[j+1][i+k] = tmp[1];
                B[j+2][i+k] = tmp[2];
                B[j+3][i+k] = tmp[3];
                B[j+0][i+k+4] = tmp[4];
                B[j+1][i+k+4] = tmp[5];
                B[j+2][i+k+4] = tmp[6];
                B[j+3][i+k+4] = tmp[7];
            }

            for (k = 0; k < 4; k++) {
                tmp[0] = A[i+k+4][j+0];
                tmp[1] = A[i+k+4][j+1];
                tmp[2] = A[i+k+4][j+2];
                tmp[3] = A[i+k+4][j+3];
                tmp[4] = A[i+k+4][j+4];
                tmp[5] = A[i+k+4][j+5];
                tmp[6] = A[i+k+4][j+6];
                tmp[7] = A[i+k+4][j+7];

                B[j+0+4][i+k] = tmp[0];
                B[j+1+4][i+k] = tmp[1];
                B[j+2+4][i+k] = tmp[2];
                B[j+3+4][i+k] = tmp[3];
                B[j+0+4][i+k+4] = tmp[4];
                B[j+1+4][i+k+4] = tmp[5];
                B[j+2+4][i+k+4] = tmp[6];
                B[j+3+4][i+k+4] = tmp[7];
            }

            for (k = 0; k < 4; k++) {
                tmp[0] = B[j+k][i+0+4];
                tmp[1] = B[j+k][i+1+4];
                tmp[2] = B[j+k][i+2+4];
                tmp[3] = B[j+k][i+3+4];

                tmp[4] = B[j+k+4][i+0];
                tmp[5] = B[j+k+4][i+1];
                tmp[6] = B[j+k+4][i+2];
                tmp[7] = B[j+k+4][i+3];

                B[j+k+4][i+0] = tmp[0];
                B[j+k+4][i+1] = tmp[1];
                B[j+k+4][i+2] = tmp[2];
                B[j+k+4][i+3] = tmp[3];

                B[j+k][i+0+4] = tmp[4];
                B[j+k][i+1+4] = tmp[5];
                B[j+k][i+2+4] = tmp[6];
                B[j+k][i+3+4] = tmp[7];
            }
        }
    } 
}
void transpose_61x67(int M, int N, int A[N][M], int B[M][N]) {
    const int BLOCK_SIZE = 17;
    int i, j;
    for (i = 0; i < N; i += BLOCK_SIZE) {
        for (j = 0; j < M; j += BLOCK_SIZE) {
            int x, y;
            for (x = i; x < MIN(N, i+BLOCK_SIZE); ++x)
                for (y = j; y < MIN(M, j+BLOCK_SIZE); ++y) 
                    B[y][x] = A[x][y];
        }
    }
}

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/* 
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded. 
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    if (32 == M && 32 == N) {
        transpose_32x32(M, N, A, B);
    }
    else if (64 == M && 64 == N) {
        transpose_64x64(M, N, A, B);
    }
    else if (61 == M && 67 == N) {
        transpose_61x67(M, N, A, B);
    }
    else {
        trans(M, N, A, B);
    }
}

/* 
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started. 
 */ 

/* 
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;
    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc); 

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc); 

}

/* 
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

