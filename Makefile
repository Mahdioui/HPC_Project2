CC = mpicc
CFLAGS = -Wall -Wextra -fopenmp -O2
LDFLAGS = -fopenmp
LDLIBS = -lm

SRC_DIR = src
OBJ_DIR = obj
BIN = epidemic_sim

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(BIN) output_*.bin

run: $(BIN)
	mpirun -np 4 ./$(BIN) config/default.conf
