# Trabalho 3 — Controle por Modelo de Referência (lab3)

Simulação completa de um robô diferencial com pipeline em múltiplas threads, controlado por realimentação via linearização e modelos de referência.
O sistema coleta métricas de temporização (período e jitter), gera logs em CSV e inclui scripts Python para análise e visualização gráfica.

# Requisitos

	GCC

	Make

	Python 3
		make deps cria .venv/ e instala pandas e matplotlib

	Ambiente alvo: Linux (usa pthread, clock_nanosleep e CLOCK_MONOTONIC).

# Estrutura do projeto

bin/        # executável final (trabalho3)
build/      # objetos .o intermediários
include/    # cabeçalhos (.h)
src/        # código-fonte C (.c)
scripts/    # scripts Python de análise
out/        # resultados (CSV, figuras, tabelas, stats)
Makefile    # automação de build e pipeline
requirements.txt
README.md


# Threads e períodos

refgen — 120 ms (gera xref, yref)

ref_model_x — 50 ms (integra y_mx)

ref_model_y — 50 ms (integra y_my)

control_v — 50 ms (calcula v1, v2)

linearize_u — 40 ms (calcula u = [v, ω])

robot — 30 ms (integra estado, publica saída)

ui_logger — ~100 ms (gera CSVs contínuos)

Horizonte de simulação padrão: 20 s.

# Para executar com carga externa

sudo apt install stress-ng

# Compilação

make

# Execução

make run

# Execução com carga de CPU

make LOAD


# Compilar em tempo real

make rt

# Compilar em tempo real com carga

make rtLOAD

# Ambiente Python e Geração de dependêncais

make deps

# Geração de gráficos

make py-plots

# Geração da tabela de métricas

make py-stats

# Limpeza - Remove artefatos de build e saídas (Opcional)

make clean

make clean-venv