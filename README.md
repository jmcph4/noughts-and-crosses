# Noughts and Crosses #

Noughts and crosses in C with no internet on an aeroplane to Dallas. It's incomplete but it cured at least some of my brainrot-induced ADHD.

## Usage ##

```
$ noughts -h
usage: noughts [-qh] [-b boardfile] [-n width] [-o outboardfile] movefile
```

```
$ python3 gen.py
$ noughts -b board.txt moves.txt
```

## Build ##

```
$ make
```

## Testing ##

```
$ python3 gen.py
$ valgrind --leak-check=full --show-leak-kinds=all noughts -qn 5000 -o result.txt moves.txt
```

