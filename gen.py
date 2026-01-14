from random import randint

VACANT_SYMBOL = '.'
BOARD_FILEPATH = "board.txt"
MOVES_FILEPATH = "moves.txt"
BOARD_SIZE = 100
NUM_MOVES = 1000


def make_board(n: int) -> str:
    return "\n".join(['.' * n for i in range(n)])

def make_moves(n: int, width: int) -> str:
    return "\n".join(
        [f"{move[0]} {move[1]}" for move in
         set([
             (randint(0, width - 1), randint(0, width - 1))
             for i in range(n)
          ])
         ])

def main():
    with open(BOARD_FILEPATH, "w") as f:
        f.write(make_board(BOARD_SIZE))

    with open(MOVES_FILEPATH, "w") as f:
        f.write(make_moves(NUM_MOVES, BOARD_SIZE))


if __name__ == "__main__":
    main()

