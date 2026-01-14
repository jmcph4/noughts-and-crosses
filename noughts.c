#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define SYMBOL_NOUGHT 'o'
#define SYMBOL_CROSS 'x'
#define SYMBOL_VACANT '.'
#define MAX_LINE_LEN 16
#define MOVE_DELIM ' '

enum player {
    NOUGHTS,
    CROSSES,
};

enum cell {
    NOUGHT = 1,
    CROSS = 2,
    VACANT = 0,
};

struct board {
    size_t width;
    enum cell* cells;
};

struct move {
    enum player player;
    size_t row;
    size_t col;
};

bool init_board(size_t width, struct board* board) {
    if (board == NULL) return false;
    board->cells = calloc(width * width, sizeof(enum cell));
    if (board->cells == NULL) return false;
    board->width = width;
    return true;
}


void free_board(struct board* board) {
    if (board == NULL) return;
    free(board->cells);
    memset(board, 0, sizeof(struct board));
}

bool get_cell(size_t row, size_t col, struct board* board, enum cell* cell) {
    if (board == NULL || cell == NULL) return false;
    *cell = board->cells[row * board->width + col];
    return true;
}

bool set_cell(size_t row, size_t col, enum cell cell, struct board* board) {
    if (board == NULL) return false;
    if (row >= board->width || col >= board->width) return false;
    board->cells[row * board->width + col] = cell;
    return true;
}

bool is_victory(struct board* board) {
    if (board == NULL) return false;
    size_t n = board->width;
    bool win_row = false;
    for (size_t i=0;i<n;i++) {
        if (board->cells[i * n] == VACANT) continue;
        win_row = true;
        for (size_t j=1;j<n;j++) {
            if (board->cells[i * n + j] != board->cells[i * n + j - 1]) {
                win_row = false;
                break;
            }
        }
        if (win_row) return true;
    }

    /* TODO(jmcph4): check columns */
    /* TODO(jmcph4): check diagonals */

    return false;
}

typedef enum board_apply_move_result {
    MOVE_OK,
    WOULD_CLOBBER,
    OUT_OF_BOUNDS,
    BAD_BOARD,
} apply_move_result;

typedef enum read_moves_result {
    READ_MOVES_OK,
    BAD_POINTER,
    MOVE_SYNTAX_ERROR,
    READ_MOVES_ALLOC_FAIL,
} read_moves_result;

read_moves_result read_moves(FILE* f, struct move** moves, size_t* len) {
    if (f == NULL || moves == NULL || len == NULL) return BAD_POINTER;

    char c = '\0';
    size_t lines = 0;
    do {
        c = fgetc(f);
        if (c == '\n') lines++;
    } while (c != EOF);

    rewind(f);

    *moves = calloc(lines, sizeof(struct move));
    if (*moves == NULL) return READ_MOVES_ALLOC_FAIL;
    *len = lines;

    char curr_line[MAX_LINE_LEN];
    memset(&curr_line, 0, MAX_LINE_LEN * sizeof(char));
    for (size_t i=0;i<lines;i++) {
        fgets(curr_line, MAX_LINE_LEN, f);
        char* col_pos = strchr(curr_line, MOVE_DELIM);
        if (col_pos == NULL) {
            free(*moves);
            *len = 0;
            return MOVE_SYNTAX_ERROR;
        }
        (*moves)[i].row = atoi(curr_line);
        (*moves)[i].col = atoi(col_pos++);
        if (i % 2 == 0) (*moves)[i].player = NOUGHTS;
        else (*moves)[i].player = CROSSES;
    }

    return READ_MOVES_OK;
}

apply_move_result apply_move(struct move* move, struct board* board) {
    if (move == NULL || board == NULL) return BAD_BOARD;
    size_t row = move->row;
    size_t col = move->col;
    enum player player = move->player;
    if (row >= board->width || col >= board->width) return OUT_OF_BOUNDS;
    enum cell cell = VACANT;
    if (!get_cell(row, col, board, &cell)) return BAD_BOARD;
    if (cell != VACANT) return WOULD_CLOBBER;
    switch (player) {
        case NOUGHTS:
            cell = NOUGHT;
            break;
        case CROSSES:
            cell = CROSS;
            break;
        default:
            return BAD_BOARD; /* NOTE(jmcph4): should never occur */
    }
    set_cell(row, col, cell, board);
    return MOVE_OK;
}

typedef enum board_read_result {
    READ_OK,
    BAD_DIMENSION,
    ILLEGAL_STATE,
    SYNTAX_ERROR,
    READ_BOARD_ALLOC_FAIL
} board_read_result;

board_read_result read_board(FILE* f, struct board* board) {
    if (f == NULL || board == NULL) return READ_OK;

    size_t n = 0;
    bool getting_width = true;

    while (getting_width) {
        switch (fgetc(f)) {
            case SYMBOL_VACANT:
            case SYMBOL_NOUGHT:
            case SYMBOL_CROSS:
                n++;
                break;
            case '\n':
                getting_width = false;
                break;
            default:
                return SYNTAX_ERROR;
        }
    }

    rewind(f);

    board->cells = calloc(n * n, sizeof(enum cell));
    if (board->cells == NULL) return READ_BOARD_ALLOC_FAIL;
    board->width = n;

    char c = '\0';
    size_t row = 0, col = 0;
    while (true) {
        c = fgetc(f);
        if (c == EOF) {
            if (col == 0) break;
            else {
                free(board->cells);
                board->width = 0;
                return BAD_DIMENSION;
            }
        }

        switch (c) {
            case SYMBOL_VACANT:
                board->cells[row * n + col] = VACANT;
                col++;
                break;
            case SYMBOL_NOUGHT:
                board->cells[row * n + col] = NOUGHT;
                col++;
                break;
            case SYMBOL_CROSS:
                board->cells[row * n + col] = CROSS;
                col++;
                break;
            case '\n':
                if (col != n) {
                    free(board->cells);
                    board->width = 0;
                    return BAD_DIMENSION;
                } else {
                    row++;
                    col = 0;
                }
                break;
            default:
                free(board->cells);
                board->width = 0;
                return SYNTAX_ERROR;
                break;
        }
    }

    return READ_OK;
}

bool write_board(FILE* f, struct board* board) {
    if (f == NULL || board == NULL) return false;
    size_t n = board->width * board->width;
    for (size_t i=0;i<n;i++) {
        if (i % board->width == 0 && i > 0) putc('\n', f);
        switch (board->cells[i]) {
            case VACANT:
                putc(SYMBOL_VACANT, f);
                break;
            case NOUGHT:
                putc(SYMBOL_NOUGHT, f);
                break;
            case CROSS:
                putc(SYMBOL_CROSS, f);
                break;
        }
    }
    putc('\n', f);
    return true;
}

void print_board(struct board* board) {
    if (board == NULL) return;
    write_board(stdout, board);
}

void usage(char** argv) {
    fprintf(
        stderr,
        "usage: %s [-qh] [-b boardfile] [-n width] [-o outboardfile] movefile\n",
        argv[0]
    );
    exit(EXIT_FAILURE);
}

int main(int argc, char** argv) {

    int opt = 0;
    size_t width = 0;
    char* board_input_filepath = NULL;
    char* board_output_filepath = NULL;
    bool quiet = false;

    while ((opt = getopt(argc, argv, "hqb:n:o:")) != -1) {
       switch (opt) {
           case 'q':
               quiet = true;
               break;
           case 'b':
               if (width != 0) usage(argv);
               board_input_filepath = optarg;
               break;
           case 'n':
               if (board_input_filepath != NULL) usage(argv);
               width = atoi(optarg);
               if (width == 0) usage(argv);
               break;
           case 'o':
               board_output_filepath = optarg;
               break;
            case 'h':
               usage(argv);
               break;
           default: /* '?' */
               usage(argv);
        }
    }

    if (optind == 1) usage(argv);

    char* move_filepath = argv[optind];

    struct board board;
    memset(&board, 0, sizeof(struct board));

    if (board_input_filepath != NULL) {
        FILE* boardfile = fopen(board_input_filepath, "r");
        if (boardfile == NULL) {
            perror("fopen");
            return EXIT_FAILURE;
        }

        board_read_result boardres = read_board(boardfile, &board);
        fclose(boardfile);
        if (boardres != READ_OK) {
            fprintf(stderr, "invalid board file\n");
            return EXIT_FAILURE;
        }
    } else {
        if (!init_board(width, &board)) {
            perror("calloc");
            return EXIT_FAILURE;
        }
    }

    if (!quiet) {
        print_board(&board);
        putchar('\n');
    }

    FILE* movefile = fopen(move_filepath, "r");
    if (movefile == NULL) {
        perror("fopen");
        free_board(&board);
        return EXIT_FAILURE;
    }

    struct move* moves = NULL;
    size_t num_moves = 0;
    read_moves_result moveres = read_moves(movefile, &moves, &num_moves);
    fclose(movefile);

    if (moveres != READ_MOVES_OK) {
        fprintf(stderr, "invalid moves file\n");
        free_board(&board);
        return EXIT_FAILURE;
    }

    for (size_t i=0;i<num_moves;i++) {
        apply_move_result applyres = apply_move(&moves[i], &board);

        if (applyres != MOVE_OK) {
            fprintf(stderr, "move #%ld illegal\n", i + 1);
            free_board(&board);
            free(moves);
            return EXIT_FAILURE;
        }

        if (!quiet) {
            print_board(&board);
            putchar('\n');
        }
    }

    if (board_output_filepath != NULL) {
        FILE* boardoutfile = fopen(board_output_filepath, "a");
        if (boardoutfile == NULL) {
            perror("fopen");
            free_board(&board);
            free(moves);
            return EXIT_FAILURE;
        }
        write_board(boardoutfile, &board);
        fclose(boardoutfile);
    }

    free_board(&board);
    free(moves);

    return EXIT_SUCCESS;
}

