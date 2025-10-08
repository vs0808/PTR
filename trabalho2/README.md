# Trabalho 2 - 

Esse projeto implementa uma simulação de robô diferencial com geração periódica de entradas, integração numérica e coleta de métricas de temporização.
Inclui também scripts em Python para análise e visualização dos resultados.

# Requisitos
    GCC
    Make
    Python 3
        Os pacotes Python são instalados em um ambiente virtual loca .venc

## Estrutura do projeto

    bin/ # executável final (trabalho2)
    build/ # objetos .o intermediários
    include/ # cabeçalhos (.h)
    src/ # código-fonte C (.c)
    scripts/ # scripts auxiliares em Python e Bash
    out/ # resultados (CSV, figuras, tabelas, stats)
    Makefile # automação de build e pipeline
    requirements.txt
    README.md

# Compilar

make 

# Executar simulação (gera out/dados.csv e out/stats.txt)

make run

# ou com carga (ex.):

make run LOAD=1

# preparar venv e deps

make deps

# gerar gráficos (Gera out/trajetoria_yf.png e out/theta_vs_t.png)

make py-plots

# gerar tabela de métricas (Gera out/stats_table.md)

make py-stats

# Remover artefatos de build e saídas (Opcional)

make clean

# Remover o ambiente virtual (Opcional)

make clean-venv

