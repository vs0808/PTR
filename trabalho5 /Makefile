# Makefile - Trabalho 3 (lab3)
CC      := gcc
CFLAGS  := -std=c17 -O2 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS := -lm -pthread
BUILD   := build
BIN     := bin
TARGET  := $(BIN)/trabalho3

# Fontes (inclui novos módulos do lab3)
# Nota: workload.c foi removido; a carga agora é feita externamente via stress-ng.
SRC := \
  src/main.c \
  src/sim.c src/timing.c src/io_log.c \
  src/matrix.c src/integral.c src/dstring.c \
  src/refgen.c src/ref_models.c src/control.c src/linearization.c src/ui_logger.c

OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))

.PHONY: all run LOAD rt rtLOAD clean dirs venv deps py-plots py-stats report clean-venv

all: dirs $(TARGET)

dirs:
	@mkdir -p $(BUILD) $(BIN) out

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# ---- Execução ----

# Execução normal (sem carga, política padrão SCHED_OTHER)
run: all
	./$(TARGET)

# Execução COM CARGA pesada (via stress-ng), ainda em SCHED_OTHER
# Equivalente a: ./bin/trabalho3 --with-load
LOAD: all
	./$(TARGET) --with-load

# Execução em modo tempo real (SCHED_FIFO) SEM carga
# Equivalente a: ./bin/trabalho3 --rt
# Obs.: normalmente exige privilégios (sudo ou capacidade CAP_SYS_NICE).
rt: all
	./$(TARGET) --rt

# Execução em modo tempo real (SCHED_FIFO) COM carga (stress-ng)
# Equivalente a: ./bin/trabalho3 --rt --with-load
rtLOAD: all
	./$(TARGET) --rt --with-load

clean:
	@rm -rf $(BUILD) $(BIN) out

# ---- Python venv & deps ----
VENV_DIR := .venv
PYTHON   := $(VENV_DIR)/bin/python
PIP      := $(VENV_DIR)/bin/pip

venv:
	@if [ ! -d "$(VENV_DIR)" ]; then \
		echo ">> Criando venv em $(VENV_DIR)"; \
		python3 -m venv "$(VENV_DIR)"; \
	fi
	@$(PYTHON) -m pip install --upgrade pip setuptools wheel

deps: venv
	@if [ ! -f requirements.txt ]; then \
		printf "pandas>=2.0\nmatplotlib>=3.7\n" > requirements.txt; \
		echo ">> Criado requirements.txt padrão"; \
	fi
	@$(PIP) install -r requirements.txt

# Gera gráficos usando out/robot.csv + out/refs.csv
py-plots: deps
	@$(PYTHON) scripts/plot_yf.py --robot out/robot.csv --refs out/refs.csv --outdir out

# Consolida stats
py-stats: deps
	@$(PYTHON) scripts/stats.py --in out/stats.txt --format $(if $(FORMAT),$(FORMAT),markdown)

# Pipeline completo (sem carga por padrão)
report: all run py-plots py-stats
	@echo ">> Relatórios prontos em out/ (png, md/tex)"

clean-venv:
	@rm -rf "$(VENV_DIR)"
