# Makefile - Trabalho 2 
# Objetivo:
#   - Compilar binário (gcc) com flags de segurança e portabilidade.
#   - Organizar artefatos em build/ (objetos) e bin/ (executável).
#   - Alvos auxiliares: run, clean, venv/deps (para scripts Python), py-plots, py-stats, report.
# Decisões:
#   - -std=c17: padroniza a versão do C.
#   - -O2 + -Wall -Wextra -Wpedantic: otimização moderada + avisos úteis.
#   - -pthread e -lm no link (threads e libm).
#   - Variáveis BUILD/BIN isolam estrutura de diretórios.
#   - 'dirs' garante pastas antes de compilar/rodar.
#   - 'report' encadeia execução -> gráficos -> tabela, gerando tudo em out/.
CC      := gcc
CFLAGS  := -std=c17 -O2 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS := -lm -pthread
BUILD   := build
BIN     := bin
TARGET  := $(BIN)/trabalho2

# Lista de fontes (ordem não importa para compilação incremental)
SRC := \
  src/main.c \
  src/sim.c src/timing.c src/io_log.c src/workload.c \
  src/matrix.c src/integral.c src/dstring.c

# Mapeia src/%.c -> build/%.o
OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))

.PHONY: all run clean dirs venv deps py-plots py-stats report clean-venv

# Alvo padrão: compila tudo
all: dirs $(TARGET)

# Garante diretórios necessários (idempotente)
dirs:
	@mkdir -p $(BUILD) $(BIN) out

# Linkagem final
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

# Regra genérica de compilação C -> objeto
$(BUILD)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# ---- Execução do binário ----
# make run           -> sem carga
# make run LOAD=1..5 -> com carga no nível informado
run: all
ifdef LOAD
	./$(TARGET) --with-load $(LOAD)
else
	./$(TARGET)
endif

# Limpa artefatos (inclui 'out' para reprocessar resultados do zero)
clean:
	@rm -rf $(BUILD) $(BIN) out

# ---- Suporte a venv e dependências Python (scripts/) ----
VENV_DIR := .venv
PYTHON   := $(VENV_DIR)/bin/python
PIP      := $(VENV_DIR)/bin/pip

# Cria venv se não existir e atualiza ferramentas de empacotamento
venv:
	@if [ ! -d "$(VENV_DIR)" ]; then \
		echo ">> Criando venv em $(VENV_DIR)"; \
		python3 -m venv "$(VENV_DIR)"; \
	fi
	@$(PYTHON) -m pip install --upgrade pip setuptools wheel

# Garante requirements.txt (mínimo) e instala dependências
deps: venv
	@if [ ! -f requirements.txt ]; then \
		echo "pandas>=2.0\nmatplotlib>=3.7" > requirements.txt; \
		echo ">> Criado requirements.txt padrão"; \
	fi
	@$(PIP) install -r requirements.txt

# Gera os gráficos a partir do CSV (requer que 'run' já tenha produzido out/dados.csv)
py-plots: deps
	@$(PYTHON) scripts/plot_yf.py

# Consolida stats.txt em Markdown/LaTeX (usa FORMAT=latex para .tex)
py-stats: deps
	@$(PYTHON) scripts/stats.py --format $(if $(FORMAT),$(FORMAT),markdown)

# Pipeline completo: compila, roda (gera CSV e stats), cria figuras e tabela
report: all run py-plots py-stats
	@echo ">> Relatórios prontos em out/ (png, md/tex)"

# Remove o ambiente virtual
clean-venv:
	@rm -rf "$(VENV_DIR)"
