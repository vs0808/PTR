"""
scripts/plot_yf.py 
Objetivo:
  - Ler 'out/dados.csv' (gerado pelo binário) e produzir:
      • out/trajetoria_yf.png  — trajetória do ponto frontal (yfx vs yfy) com eixos iguais
      • out/theta_vs_t.png     — evolução do heading (theta) ao longo do tempo
Uso:
  python3 scripts/plot_yf.py
  python3 scripts/plot_yf.py --in outro.csv --outdir out_figs

Decisões:
  - Valida a presença das colunas esperadas (robustez contra CSV antigo/corrompido).
  - Converte tipos para numérico com 'coerce' e elimina NaN (pipeline previsível).
  - Ordena por t_s e remove duplicatas em t_s (gráficos mais limpos).
  - Eixos iguais na trajetória para evitar distorção visual.
  - PNG com dpi=150.
"""

import argparse
import os
import sys
import pandas as pd
import matplotlib.pyplot as plt

# Contrato esperado do CSV (coincide com io_log.h/log_write_header)
EXPECTED_COLS = ["t_s", "v", "omega", "yfx", "yfy", "theta"]

def _ensure_numeric(df, cols):
    """Converte colunas para numérico; valores inválidos viram NaN (coerce)."""
    for c in cols:
        df[c] = pd.to_numeric(df[c], errors="coerce")
    return df

def main():
    ap = argparse.ArgumentParser()
    # --in é reservado em Python; usamos dest="in_path" para evitar conflito com 'in'
    ap.add_argument("--in", dest="in_path", default="out/dados.csv",
                    help="CSV de entrada (padrão: out/dados.csv)")
    ap.add_argument("--outdir", default="out",
                    help="Diretório de saída (padrão: out)")
    args = ap.parse_args()

    in_path = args.in_path
    outdir = args.outdir

    # Falha cedo com mensagem clara se o arquivo não existir
    if not os.path.exists(in_path):
        print(f"Arquivo {in_path} não encontrado.")
        sys.exit(1)

    # Garante que o diretório de saída exista (idempotente)
    os.makedirs(outdir, exist_ok=True)

    # Lê CSV (encoding padrão do pandas cobre ASCII/UTF-8; cabeçalho esperado)
    df = pd.read_csv(in_path)

    # Confere colunas para evitar KeyError mais à frente
    if not set(EXPECTED_COLS).issubset(df.columns):
        print("CSV não contém as colunas esperadas: " + ", ".join(EXPECTED_COLS))
        sys.exit(2)

    # Tipos numéricos e higienização básica
    df = _ensure_numeric(df, EXPECTED_COLS)
    df = df.dropna(subset=EXPECTED_COLS)
    # Ordena por tempo e remove duplicatas de amostras em t_s
    df = df.sort_values("t_s").drop_duplicates(subset=["t_s"]).reset_index(drop=True)

    # --- Figura 1: trajetória no plano XY ---
    plt.figure()
    # marker="." para visualizar densidade de pontos; linestyle="-" para continuidade
    plt.plot(df["yfx"], df["yfy"], marker=".", linestyle="-", label="trajetória y_f")
    plt.xlabel("x (m)")
    plt.ylabel("y (m)")
    plt.title("Trajetória do ponto à frente (y_f)")
    plt.axis("equal")          # evita distorção (mesma escala x/y)
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    fig1_path = os.path.join(outdir, "trajetoria_yf.png")
    plt.savefig(fig1_path, dpi=150)
    plt.close()

    # --- Figura 2: heading ao longo do tempo ---
    plt.figure()
    plt.plot(df["t_s"], df["theta"], linestyle="-", label="theta (rad)")
    plt.xlabel("tempo (s)")
    plt.ylabel("theta (rad)")
    plt.title("Evolução do heading")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    fig2_path = os.path.join(outdir, "theta_vs_t.png")
    plt.savefig(fig2_path, dpi=150)
    plt.close()

    print(f"Gráficos salvos em {fig1_path} e {fig2_path}")

if __name__ == "__main__":
    main()
